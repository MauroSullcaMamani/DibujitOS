#include "mm.h"

#define FRAMES (UINT64_C(4) * 1024 * 1024 * 1024 / PAGE_SIZE)
#define LAPIC_VA UINT64_C(0xffffc00000000000)
#define TEST_VA (LAPIC_VA + PAGE_SIZE)

static uint64_t allocated[FRAMES / 64], usable[FRAMES / 64];
static uintptr_t direct_map;
static unsigned frame_lock, heap_lock;
static size_t first_word, available, total;
static paddr_t root;
static volatile bool testing;
static uint64_t faults;
static _Alignas(16) unsigned char storage[256 * 1024];

struct chunk {
    size_t size;
    struct chunk *next;
    uint64_t free, padding;
};

static struct chunk *heap;

void *phys_ptr(paddr_t pa) { return (void *)(direct_map + pa); }
paddr_t mm_root(void) { return root; }

static void add_region(uint64_t base, uint64_t length, uint64_t floor, uint64_t ceiling)
{
    if (base >= ceiling || length > UINT64_MAX - base)
        return;
    uint64_t start = base < floor ? floor : base;
    uint64_t end = base + length < ceiling ? base + length : ceiling;
    for (size_t i = (start + PAGE_SIZE - 1) / PAGE_SIZE; i < end / PAGE_SIZE; ++i) {
        uint64_t mask = UINT64_C(1) << (i % 64);
        if (!(usable[i / 64] & mask)) {
            usable[i / 64] |= mask;
            ++available;
        }
    }
}

void mm_init(bool bios)
{
    direct_map = bios ? UINT64_C(0xffffffff80000000) : limine_hhdm();
    __asm__ volatile("mov %%cr3,%0" : "=r"(root));
    root &= MP_ADDR;
    if (bios) {
        extern char __kernel_end[];
        struct e820 { uint64_t base, length; uint32_t type, flags; };
        uint16_t count = *(const uint16_t *)phys_ptr(0x5000);
        const struct e820 *map = phys_ptr(0x5010);
        for (size_t i = 0; i < count && i < 96; ++i)
            if (map[i].type == 1)
                add_region(map[i].base, map[i].length, (uintptr_t)__kernel_end - direct_map, 1u << 30);
    } else {
        struct boot_region map[128];
        size_t count = limine_regions(map, 128);
        for (size_t i = 0; i < count; ++i)
            add_region(map[i].base, map[i].length, 0x100000, FRAMES * PAGE_SIZE);
    }
    total = available;
    heap = (struct chunk *)storage;
    *heap = (struct chunk){.size = sizeof(storage) - sizeof(*heap), .free = 1};
}

paddr_t pmm_alloc(void)
{
    uint64_t irq = spin_lock(&frame_lock);
    for (size_t word = first_word; word < FRAMES / 64; ++word) {
        uint64_t bits = usable[word] & ~allocated[word];
        if (!bits)
            continue;
        unsigned bit = __builtin_ctzll(bits);
        allocated[word] |= UINT64_C(1) << bit;
        --available;
        first_word = word;
        spin_unlock(&frame_lock, irq);
        return (word * 64 + bit) * PAGE_SIZE;
    }
    spin_unlock(&frame_lock, irq);
    return 0;
}

void pmm_release(paddr_t pa)
{
    size_t frame = pa / PAGE_SIZE;
    if (frame >= FRAMES || pa % PAGE_SIZE)
        return;
    uint64_t irq = spin_lock(&frame_lock);
    uint64_t mask = UINT64_C(1) << (frame % 64);
    if (allocated[frame / 64] & mask) {
        allocated[frame / 64] &= ~mask;
        ++available;
        if (frame / 64 < first_word)
            first_word = frame / 64;
    }
    spin_unlock(&frame_lock, irq);
}

uint64_t *mm_pte(paddr_t table_pa, uintptr_t va, unsigned flags, bool create)
{
    uint64_t *table = phys_ptr(table_pa);
    for (unsigned shift = 39; shift > 12; shift -= 9) {
        uint64_t *entry = &table[(va >> shift) & 511];
        if (!(*entry & MP_P)) {
            if (!create)
                return NULL;
            paddr_t frame = pmm_alloc();
            if (!frame)
                return NULL;
            memset(phys_ptr(frame), 0, PAGE_SIZE);
            *entry = frame | MP_P | MP_W | (flags & MP_U);
        }
        if ((*entry & 128) || ((flags & MP_U) && !(*entry & MP_U)))
            return NULL;
        table = phys_ptr(*entry & MP_ADDR);
    }
    return &table[(va >> 12) & 511];
}

void mm_invalidate(uintptr_t va)
{
    __asm__ volatile("invlpg (%0)" : : "r"(va) : "memory");
}

void *mm_map_mmio(paddr_t pa)
{
    uint64_t *entry = mm_pte(root, LAPIC_VA, 0, true);
    if (!entry || pa % PAGE_SIZE)
        return NULL;
    *entry = pa | MP_P | MP_W | MP_CD;
    mm_invalidate(LAPIC_VA);
    return (void *)LAPIC_VA;
}

void *kmalloc(size_t size)
{
    if (!size || size > sizeof(storage))
        return NULL;
    size = (size + 15) & ~(size_t)15;
    uint64_t irq = spin_lock(&heap_lock);
    for (struct chunk *chunk = heap; chunk; chunk = chunk->next) {
        if (!chunk->free || chunk->size < size)
            continue;
        if (chunk->size >= size + sizeof(*chunk) + 16) {
            struct chunk *next = (void *)((unsigned char *)(chunk + 1) + size);
            *next = (struct chunk){.size = chunk->size - size - sizeof(*chunk),
                                   .next = chunk->next, .free = 1};
            chunk->size = size;
            chunk->next = next;
        }
        chunk->free = 0;
        spin_unlock(&heap_lock, irq);
        return chunk + 1;
    }
    spin_unlock(&heap_lock, irq);
    return NULL;
}

void kfree(void *ptr)
{
    uint64_t irq = spin_lock(&heap_lock);
    struct chunk *prev = NULL;
    for (struct chunk *chunk = heap; chunk; prev = chunk, chunk = chunk->next) {
        if (chunk + 1 != ptr || chunk->free)
            continue;
        chunk->free = 1;
        if (chunk->next && chunk->next->free) {
            chunk->size += sizeof(*chunk) + chunk->next->size;
            chunk->next = chunk->next->next;
        }
        if (prev && prev->free) {
            prev->size += sizeof(*chunk) + chunk->size;
            prev->next = chunk->next;
        }
        break;
    }
    spin_unlock(&heap_lock, irq);
}

bool mm_fault(uintptr_t address, uint64_t error)
{
    __atomic_add_fetch(&faults, 1, __ATOMIC_RELAXED);
    if (error & (MP_P | MP_U | 8))
        return false;
    if (address != TEST_VA || !testing)
        return swap_fault(address);
    uint64_t *entry = mm_pte(root, address, 0, false);
    paddr_t frame = pmm_alloc();
    if (!entry || !frame)
        return false;
    *entry = frame | MP_P | MP_W;
    mm_invalidate(address);
    puts("PAGE FAULT CR2=");
    print_hex(address);
    puts(" error=");
    print_hex(error);
    puts("\n");
    return true;
}

bool mm_test(void)
{
    void *first = kmalloc(100), *second = kmalloc(100);
    if (!first || !second) {
        kfree(first);
        kfree(second);
        return false;
    }
    kfree(first);
    kfree(second);
    void *merged = kmalloc(220);
    kfree(merged);

    uint64_t *entry = mm_pte(root, TEST_VA, 0, true);
    if (!entry || *entry)
        return false;
    volatile uint64_t *word = (void *)TEST_VA;
    testing = true;
    *word = UINT64_C(0x444942554a49544f);
    bool match = *word == UINT64_C(0x444942554a49544f);
    testing = false;
    paddr_t frame = *entry & MP_ADDR;
    *entry = 0;
    mm_invalidate(TEST_VA);
    pmm_release(frame);
    return match && merged == first;
}

void mm_info(void)
{
    uint64_t irq = spin_lock(&frame_lock);
    size_t free = available;
    spin_unlock(&frame_lock, irq);
    puts("marcos total=");
    print_uint(total);
    puts(" libres=");
    print_uint(free);
    puts(" page_faults=");
    print_uint(__atomic_load_n(&faults, __ATOMIC_RELAXED));
    puts("\n");
}

void mm_snapshot(uint64_t *all, uint64_t *free)
{
    uint64_t irq = spin_lock(&frame_lock);
    *all = total;
    *free = available;
    spin_unlock(&frame_lock, irq);
}
