#ifndef DIBUJITOS_MM_H
#define DIBUJITOS_MM_H
#include "boot.h"

typedef uint64_t paddr_t;
enum { MP_P = 1, MP_W = 2, MP_U = 4, MP_CD = 16, MP_A = 32, MP_D = 64 };
#define MP_ADDR UINT64_C(0x000ffffffffff000)

void mm_init(bool bios);
paddr_t mm_root(void);
void *phys_ptr(paddr_t pa);
paddr_t pmm_alloc(void);
void pmm_release(paddr_t pa);
uint64_t *mm_pte(paddr_t root, uintptr_t va, unsigned flags, bool create);
void mm_invalidate(uintptr_t va);
void *mm_map_mmio(paddr_t pa);
bool mm_fault(uintptr_t address, uint64_t error);
bool mm_test(void);
void mm_info(void);
void mm_snapshot(uint64_t *all, uint64_t *free);
void *kmalloc(size_t size);
void kfree(void *ptr);
bool swap_fault(uintptr_t va);
bool swap_test(void);
bool swap_bench(void);
void swap_info(void);
bool ata_page(uint32_t sector, void *data, bool write);
#endif
