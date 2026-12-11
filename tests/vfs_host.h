#define DIBUJITOS_KERNEL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

uint64_t spin_lock(unsigned *lock);
void spin_unlock(unsigned *lock, uint64_t flags);
int puts(const char *text);
void print_uint(uint64_t value);
