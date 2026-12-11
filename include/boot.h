#ifndef DIBUJITOS_BOOT_H
#define DIBUJITOS_BOOT_H

#include "kernel.h"

struct boot_region {
    uint64_t base;
    uint64_t length;
};

bool limine_ready(void);
uintptr_t limine_hhdm(void);
size_t limine_regions(struct boot_region *regions, size_t capacity);
size_t limine_cpu_ids(unsigned *ids, size_t capacity);
void limine_start_aps(void (*entry)(void));

#endif
