#include "vfs.h"
#include "sched.h"
#include <stdio.h>
#include <stdlib.h>

uint64_t spin_lock(unsigned *lock) { (void)lock; return 0; }
void spin_unlock(unsigned *lock, uint64_t flags) { (void)lock; (void)flags; }
void *kmalloc(size_t size) { return malloc(size); }
void kfree(void *allocation) { free(allocation); }
unsigned sched_online(void) { return 0; }
uint64_t sched_ticks(unsigned cpu) { (void)cpu; return 0; }
size_t sched_snapshot(struct thread_view *out, size_t capacity)
{
    (void)out;
    (void)capacity;
    return 0;
}
void mm_snapshot(uint64_t *total, uint64_t *available) { *total = *available = 0; }
void print_uint(uint64_t value) { printf("%llu", (unsigned long long)value); }

static bool test_truncate(void)
{
    int old = vfs_open("/log", VFS_CREATE | VFS_WRITE);
    if (old < 0 || vfs_write(old, "ABCDE", 5) != 5)
        return false;
    int trunc = vfs_open("/log", VFS_TRUNCATE | VFS_WRITE);
    if (trunc < 0 || vfs_close(trunc) || vfs_write(old, "Z", 1) != 1 || vfs_close(old))
        return false;
    int fd = vfs_open("/log", 0);
    char result[6];
    return fd >= 0 && vfs_read(fd, result, sizeof(result)) == (long)sizeof(result) &&
           memcmp(result, "\0\0\0\0\0Z", sizeof(result)) == 0 && vfs_close(fd) == 0;
}

static bool test_paths(void)
{
    char name[] = "abcdefghijklmnopqrstuvwxyz12345";
    char absolute[256] = "";
    for (unsigned i = 0; i < 7; ++i) {
        name[0] = '0' + i;
        if (vfs_mkdir(name) || vfs_chdir(name))
            return false;
        strcat(absolute, "/");
        strcat(absolute, name);
    }
    if (vfs_mkdir(name) >= 0 || vfs_chdir(absolute) || vfs_mkdir("short") ||
        vfs_chdir("short") || vfs_chdir("/") || vfs_chdir(absolute))
        return false;
    return vfs_chdir("short") == 0;
}

int main(void)
{
    vfs_init();
    if (!test_truncate() || !test_paths() ||
        vfs_open("/proc/meminfo", VFS_WRITE | VFS_TRUNCATE) >= 0) {
        puts("FAIL VFS regression");
        return 1;
    }
    puts("PASS VFS: truncate, path limit, read-only proc");
    return 0;
}
