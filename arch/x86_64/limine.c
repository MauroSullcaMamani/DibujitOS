#include "boot.h"
#include "limine.h"

#define REQ __attribute__((used, section(".limine_requests")))

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t start_marker[] = LIMINE_REQUESTS_START_MARKER;
REQ static volatile uint64_t base_revision[] = LIMINE_BASE_REVISION(4);
REQ static volatile struct limine_hhdm_request hhdm = {.id = LIMINE_HHDM_REQUEST_ID};
REQ static volatile struct limine_mp_request mp = {.id = LIMINE_MP_REQUEST_ID};
REQ static volatile struct limine_memmap_request memmap = {.id = LIMINE_MEMMAP_REQUEST_ID};
REQ static volatile struct limine_paging_mode_request paging = {
    .id = LIMINE_PAGING_MODE_REQUEST_ID,
    .mode = LIMINE_PAGING_MODE_X86_64_4LVL,
    .min_mode = LIMINE_PAGING_MODE_X86_64_4LVL,
    .max_mode = LIMINE_PAGING_MODE_X86_64_4LVL,
};
__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t end_marker[] = LIMINE_REQUESTS_END_MARKER;

static void (*ap_entry)(void);

bool limine_ready(void)
{
    return LIMINE_BASE_REVISION_SUPPORTED(base_revision) && hhdm.response && memmap.response;
}

uintptr_t limine_hhdm(void)
{
    return hhdm.response->offset;
}

size_t limine_regions(struct boot_region *regions, size_t capacity)
{
    size_t count = 0;
    const struct limine_memmap_response *map = memmap.response;
    for (size_t i = 0; i < map->entry_count && count < capacity; ++i) {
        const struct limine_memmap_entry *entry = map->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE)
            regions[count++] = (struct boot_region){entry->base, entry->length};
    }
    return count;
}

size_t limine_cpu_ids(unsigned *ids, size_t capacity)
{
    struct limine_mp_response *response = mp.response;
    if (!response || !capacity)
        return 0;
    size_t count = 1;
    ids[0] = response->bsp_lapic_id;
    for (size_t i = 0; i < response->cpu_count && count < capacity; ++i) {
        unsigned id = response->cpus[i]->lapic_id;
        if (id != ids[0])
            ids[count++] = id;
    }
    return count;
}

static void run_ap(struct limine_mp_info *cpu)
{
    (void)cpu;
    ap_entry();
    panic("AP returned");
}

void limine_start_aps(void (*entry)(void))
{
    struct limine_mp_response *response = mp.response;
    if (!response)
        return;
    ap_entry = entry;
    unsigned started = 1;
    for (size_t i = 0; i < response->cpu_count && started < MAX_CPUS; ++i) {
        struct limine_mp_info *cpu = response->cpus[i];
        if (cpu->lapic_id != response->bsp_lapic_id) {
            __atomic_store_n(&cpu->goto_address, run_ap, __ATOMIC_RELEASE);
            ++started;
        }
    }
}
