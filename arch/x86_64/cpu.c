#include "x86.h"

struct __attribute__((packed)) desc_ptr { uint16_t limit; uint64_t base; };
struct __attribute__((packed)) gate {
    uint16_t low, selector;
    uint8_t ist, type;
    uint16_t middle;
    uint32_t high, zero;
};
struct __attribute__((packed)) tss {
    uint32_t reserved;
    uint64_t rsp[3], pad;
    uint64_t ist[7], pad2;
    uint16_t pad3, iomap;
};
static struct tss tss[MAX_CPUS];
static uint64_t gdt[MAX_CPUS][7];
static struct gate idt[256];
static volatile uint32_t *lapic;
static uint32_t timer_count = 1000000;
extern uintptr_t isr_table[];
extern void arch_gdt_load(struct desc_ptr *gdtr);

unsigned x86_cpu_id(void)
{
    return lapic[0x20 / 4] >> 24;
}

static void lapic_write(unsigned reg, uint32_t value)
{
    lapic[reg / 4] = value;
    (void)lapic[0x20 / 4];
}

void x86_ack(void) { lapic_write(0xb0, 0); }

void x86_init(void)
{
    uint32_t low, high;
    __asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(0x1bu));
    lapic = mm_map_mmio(((uint64_t)high << 32 | low) & MP_ADDR);
    if (!lapic)
        panic("LAPIC mapping");
    out8(0x21, 255);
    out8(0xa1, 255);
    for (unsigned i = 0; i < 256; ++i) {
        uintptr_t handler = isr_table[i];
        idt[i] = (struct gate){handler, 8, 0, i == 128 ? 0xee : 0x8e,
                               handler >> 16, handler >> 32, 0};
    }
}

void x86_cpu_init(unsigned cpu)
{
    uint64_t *table = gdt[cpu];
    table[1] = UINT64_C(0x00af9a000000ffff);
    table[2] = UINT64_C(0x00cf92000000ffff);
    table[3] = UINT64_C(0x00cff2000000ffff);
    table[4] = UINT64_C(0x00affa000000ffff);
    uintptr_t base = (uintptr_t)&tss[cpu];
    tss[cpu].iomap = sizeof(tss[cpu]);
    table[5] = (sizeof(tss[cpu]) - 1) | ((base & 0xffffff) << 16) |
               (UINT64_C(0x89) << 40) | ((base & UINT64_C(0xff000000)) << 32);
    table[6] = base >> 32;
    struct desc_ptr gdtr = {sizeof(gdt[cpu]) - 1, (uintptr_t)table};
    struct desc_ptr idtr = {sizeof(idt) - 1, (uintptr_t)idt};
    arch_gdt_load(&gdtr);
    __asm__ volatile("lidt %0" : : "m"(idtr) : "memory");

    lapic_write(0x80, 0);
    lapic_write(0x350, 1u << 16);
    lapic_write(0x360, 1u << 16);
    lapic_write(0x370, 1u << 16);
    lapic_write(0xf0, 0x1ff);
    lapic_write(0x3e0, 3); /* Divide by 16. */
}

void x86_calibrate(void)
{
    /* Measure a single 10 ms PIT channel 2 interval. */
    out8(0x61, in8(0x61) & 0xfc);
    out8(0x43, 0xb0);
    out8(0x42, 11932 & 255);
    out8(0x42, 11932 >> 8);
    lapic_write(0x320, (1u << 16) | IRQ_TIMER);
    lapic_write(0x380, UINT32_MAX);
    out8(0x61, (in8(0x61) & 0xfd) | 1);
    for (unsigned i = 0; i < 2000000; ++i) {
        if (in8(0x61) & 32) {
            uint32_t measured = UINT32_MAX - lapic[0x390 / 4];
            if (measured >= 500)
                timer_count = measured;
            break;
        }
    }
    out8(0x61, in8(0x61) & 0xfe);
}

void x86_timer(uint32_t count)
{
    lapic_write(0x320, (1u << 17) | IRQ_TIMER);
    lapic_write(0x380, count ? count : timer_count);
}

void x86_rsp0(unsigned cpu, uintptr_t stack)
{
    tss[cpu].rsp[0] = stack;
}
