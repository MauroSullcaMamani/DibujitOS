#include "mm.h"

#define SWAP_VA UINT64_C(0xffffc00000200000)
enum { PAGE_COUNT = 16, FRAME_COUNT = 8 };

struct resident {
    paddr_t frame;
    int page;
};

static struct resident pool[FRAME_COUNT];
static bool stored[PAGE_COUNT];
static volatile bool active;
static unsigned hand;
static uint64_t ins, outs, faults;
static bool fifo;

static uintptr_t address(unsigned page) { return SWAP_VA + page * PAGE_SIZE; }
static uint64_t *pte(unsigned page) { return mm_pte(mm_root(), address(page), 0, false); }

bool swap_fault(uintptr_t va)
{
    if (!active || va < SWAP_VA || va >= address(PAGE_COUNT))
        return false;
    ++faults;
    unsigned page = (va - SWAP_VA) / PAGE_SIZE;
    struct resident *victim = &pool[hand];
    while (victim->page >= 0) {
        unsigned old = (unsigned)victim->page;
        uint64_t *entry = pte(old);
        if (!fifo && (*entry & MP_A)) {
            *entry &= ~(uint64_t)MP_A;
            mm_invalidate(address(old));
            hand = (hand + 1) % FRAME_COUNT;
            victim = &pool[hand];
            continue;
        }
        if (*entry & MP_D) {
            if (!ata_page(8 + old * 8, phys_ptr(victim->frame), true))
                return false;
            ++outs;
            stored[old] = true;
        }
        *entry = 0;
        mm_invalidate(address(old));
        break;
    }
    if (stored[page]) {
        if (!ata_page(8 + page * 8, phys_ptr(victim->frame), false))
            return false;
        ++ins;
    } else {
        memset(phys_ptr(victim->frame), 0, PAGE_SIZE);
    }
    *pte(page) = victim->frame | MP_P | MP_W;
    mm_invalidate(address(page));
    victim->page = (int)page;
    hand = (hand + 1) % FRAME_COUNT;
    return true;
}

void swap_info(void)
{
    puts("swap page-ins=");
    print_uint(ins);
    puts(" page-outs=");
    print_uint(outs);
    puts("\n");
}

static bool swap_run(bool fifo_policy, bool locality)
{
    static const char signature[] = "DIBUJITOS-SWAP1";
    paddr_t verify = pmm_alloc();
    if (!verify)
        return false;
    char *header = phys_ptr(verify);
    bool disk = ata_page(0, header, false);
    for (size_t i = 0; disk && i < sizeof(signature) - 1; ++i)
        disk = header[i] == signature[i];
    pmm_release(verify);
    if (!disk) {
        puts("swap: disco IDE de laboratorio ausente\n");
        return false;
    }
    for (unsigned i = 0; i < PAGE_COUNT; ++i)
        if (!mm_pte(mm_root(), address(i), 0, true))
            return false;
    for (unsigned i = 0; i < FRAME_COUNT; ++i) {
        pool[i] = (struct resident){pmm_alloc(), -1};
        if (!pool[i].frame) {
            while (i)
                pmm_release(pool[--i].frame);
            return false;
        }
    }

    memset(stored, 0, sizeof(stored));
    uint64_t before_in = ins, before_out = outs, before_faults = faults;
    fifo = fifo_policy;
    hand = 0;
    active = true;
    for (unsigned i = 0; i < PAGE_COUNT; ++i) {
        volatile uint8_t *page = (void *)address(i);
        for (unsigned j = 0; j < PAGE_SIZE; ++j)
            page[j] = (uint8_t)(i * 31 + j);
    }
    bool match = true;
    if (locality) {
        /* Page 15 is hot while pages 0-7 cycle through the resident set. */
        for (unsigned i = 0; i < 48; ++i) {
            unsigned page = i % 2 ? 15 : (i / 2) % 8;
            volatile uint8_t *data = (void *)address(page);
            if (*data != (uint8_t)(page * 31))
                match = false;
        }
    }
    for (unsigned i = 0; i < PAGE_COUNT; ++i) {
        volatile uint8_t *page = (void *)address(i);
        for (unsigned j = 0; j < PAGE_SIZE; ++j)
            if (page[j] != (uint8_t)(i * 31 + j))
                match = false;
    }
    active = false;
    for (unsigned i = 0; i < PAGE_COUNT; ++i) {
        *pte(i) = 0;
        mm_invalidate(address(i));
    }
    for (unsigned i = 0; i < FRAME_COUNT; ++i)
        pmm_release(pool[i].frame);
    puts(fifo ? "FIFO " : "Clock ");
    puts(locality ? "locality faults=" : "sequential faults=");
    print_uint(faults - before_faults);
    puts(" reads=");
    print_uint(ins - before_in);
    puts(" writes=");
    print_uint(outs - before_out);
    puts("\n");
    return match && ins > before_in && outs > before_out;
}

bool swap_test(void)
{
    return swap_run(false, false);
}

bool swap_bench(void)
{
    bool ok = true;
    for (unsigned locality = 0; locality < 2; ++locality) {
        ok = swap_run(false, locality) && ok;
        ok = swap_run(true, locality) && ok;
    }
    return ok;
}
