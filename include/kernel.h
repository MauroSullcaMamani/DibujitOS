#ifndef DIBUJITOS_KERNEL_H
#define DIBUJITOS_KERNEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BIOS_MAGIC 0x44534249
#define PAGE_SIZE 4096u
#define MAX_CPUS 4u

static inline void out8(uint16_t port, uint8_t value)
{
    __asm__ volatile("outb %0,%1" : : "a"(value), "Nd"(port));
}

static inline uint8_t in8(uint16_t port)
{
    uint8_t value;
    __asm__ volatile("inb %1,%0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void pause_cpu(void) { __asm__ volatile("pause"); }
static inline void halt_cpu(void) { __asm__ volatile("hlt"); }
static inline void irq_off(void) { __asm__ volatile("cli" : : : "memory"); }
static inline void irq_on(void) { __asm__ volatile("sti" : : : "memory"); }

static inline uint64_t irq_save(void)
{
    uint64_t flags;
    __asm__ volatile("pushfq; pop %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

static inline void irq_restore(uint64_t flags)
{
    if (flags & 512)
        irq_on();
}

static inline uint64_t spin_lock(unsigned *lock)
{
    uint64_t flags = irq_save();
    while (__atomic_exchange_n(lock, 1, __ATOMIC_ACQUIRE))
        pause_cpu();
    return flags;
}

static inline void spin_unlock(unsigned *lock, uint64_t flags)
{
    __atomic_store_n(lock, 0, __ATOMIC_RELEASE);
    irq_restore(flags);
}

void serial_init(void);
int serial_get(void);
void serial_put(char ch);
void serial_aux(char ch);
void puts(const char *text);
void print_uint(uint64_t value);
void print_hex(uint64_t value);
void *memset(void *dst, int value, size_t size);
void *memcpy(void *dst, const void *src, size_t size);
size_t strlen(const char *text);
int strcmp(const char *left, const char *right);
_Noreturn void panic(const char *reason);

#endif
