#include "kernel.h"

void *memset(void *dst, int value, size_t size)
{
    uint8_t *bytes = dst;
    for (size_t i = 0; i < size; ++i)
        bytes[i] = (uint8_t)value;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t size)
{
    uint8_t *output = dst;
    const uint8_t *input = src;
    for (size_t i = 0; i < size; ++i)
        output[i] = input[i];
    return dst;
}

size_t strlen(const char *text)
{
    size_t size = 0;
    while (text[size])
        ++size;
    return size;
}

int strcmp(const char *left, const char *right)
{
    while (*left && *left == *right) {
        ++left;
        ++right;
    }
    return (uint8_t)*left - (uint8_t)*right;
}

void puts(const char *text)
{
    while (*text)
        serial_put(*text++);
}

void print_uint(uint64_t value)
{
    char digits[20];
    unsigned size = 0;
    do {
        digits[size++] = '0' + value % 10;
        value /= 10;
    } while (value);
    while (size)
        serial_put(digits[--size]);
}

void print_hex(uint64_t value)
{
    puts("0x");
    for (int n = 60; n >= 0; n -= 4)
        serial_put("0123456789abcdef"[(value >> n) & 15]);
}

_Noreturn void panic(const char *reason)
{
    irq_off();
    puts("PANIC ");
    puts(reason);
    puts("\n");
    out8(0xf4, 0x7f);
    for (;;)
        halt_cpu();
}
