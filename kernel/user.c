#include "sched.h"

#define USER_CODE UINT64_C(0x400000)
#define USER_STACK (USER_CODE + PAGE_SIZE)
extern const uint8_t user_demo_start[], user_demo_end[];
extern const uint8_t user_fault_start[], user_fault_end[];
static bool valid_write, invalid_write, yielded, exited;

enum segment_access { SEG_READ = 1, SEG_WRITE = 2, SEG_EXEC = 4 };
struct segment { uintptr_t base; size_t length; unsigned access; };
static const struct segment user_segments[] = {
    {USER_CODE, PAGE_SIZE, SEG_READ | SEG_EXEC},
    {USER_STACK, PAGE_SIZE, SEG_READ | SEG_WRITE},
};

static bool segment_translate(const struct segment *segment, size_t offset,
                              size_t size, unsigned access, uintptr_t *va)
{
    if ((segment->access & access) != access || offset >= segment->length ||
        size > segment->length - offset || offset > UINTPTR_MAX - segment->base)
        return false;
    *va = segment->base + offset;
    return true;
}

static bool user_read_range(uintptr_t address, size_t size)
{
    for (size_t i = 0; i < sizeof(user_segments) / sizeof(*user_segments); ++i) {
        const struct segment *segment = &user_segments[i];
        uintptr_t translated;
        if (address >= segment->base &&
            segment_translate(segment, address - segment->base, size, SEG_READ, &translated))
            return true;
    }
    return false;
}

bool user_syscall(struct irq_frame *frame)
{
    if ((frame->cs & 3) != 3) {
        frame->rax = (uint64_t)-1;
        return false;
    }
    switch (frame->rax) {
    case 0:
        if (frame->rsi > 256 || !user_read_range(frame->rdi, frame->rsi)) {
            invalid_write = true;
            frame->rax = (uint64_t)-14;
            return false;
        }
        for (size_t i = 0; i < frame->rsi; ++i)
            serial_put(((const char *)frame->rdi)[i]);
        valid_write = true;
        frame->rax = frame->rsi;
        return false;
    case 1:
        yielded = true;
        return true;
    case 2:
        exited = frame->rdi == 0;
        return true;
    default:
        frame->rax = (uint64_t)-38;
        return false;
    }
}

static void release_tables(paddr_t frame, unsigned level, size_t count)
{
    if (level) {
        uint64_t *table = phys_ptr(frame);
        for (size_t i = 0; i < count; ++i)
            if (table[i] & MP_P)
                release_tables(table[i] & MP_ADDR, level - 1, 512);
    }
    pmm_release(frame);
}

static paddr_t map_test_segment(paddr_t root, uintptr_t va, uint8_t value)
{
    uint64_t *entry = mm_pte(root, va, MP_U, true);
    paddr_t frame = entry ? pmm_alloc() : 0;
    if (!frame)
        return 0;
    *(uint8_t *)phys_ptr(frame) = value;
    *entry = frame | MP_P | MP_U | MP_W;
    return frame;
}

bool segment_test(void)
{
    uintptr_t va;
    bool valid = segment_translate(&user_segments[1], 24, 1, SEG_WRITE, &va);
    paddr_t roots[2] = {pmm_alloc(), pmm_alloc()};
    if (!roots[0] || !roots[1]) {
        pmm_release(roots[0]);
        pmm_release(roots[1]);
        return false;
    }
    paddr_t frames[2] = {0};
    bool page_ok = valid && va == USER_STACK + 24;
    for (unsigned i = 0; i < 2; ++i) {
        memset(phys_ptr(roots[i]), 0, PAGE_SIZE);
        frames[i] = page_ok ? map_test_segment(roots[i], va, (uint8_t)(i + 1)) : 0;
        uint64_t *mapped = frames[i] ? mm_pte(roots[i], va, MP_U, false) : NULL;
        page_ok = mapped && (*mapped & MP_ADDR) == frames[i] &&
                  *(const uint8_t *)phys_ptr(frames[i]) == i + 1;
    }
    page_ok &= frames[0] != frames[1];
    bool limit = !segment_translate(&user_segments[1], PAGE_SIZE - 1, 2, SEG_READ, &va);
    bool permission = !segment_translate(&user_segments[0], 0, 1, SEG_WRITE, &va);
    puts(page_ok ? "segment valid -> page mapped\n" : "segment mapping failed\n");
    puts(limit ? "segment limit rejected\n" : "segment limit failed\n");
    puts(permission ? "segment permission rejected\n" : "segment permission failed\n");
    release_tables(roots[0], 4, 256);
    release_tables(roots[1], 4, 256);
    return page_ok && limit && permission;
}

static bool run_user(const uint8_t *program, size_t length)
{
    if (!length || length > PAGE_SIZE)
        return false;
    paddr_t root = pmm_alloc(), code = pmm_alloc(), stack = pmm_alloc();
    if (!root || !code || !stack) {
        pmm_release(root);
        pmm_release(code);
        pmm_release(stack);
        return false;
    }
    uint64_t *table = phys_ptr(root);
    memset(table, 0, PAGE_SIZE / 2);
    memcpy(table + 256, (const uint64_t *)phys_ptr(mm_root()) + 256, PAGE_SIZE / 2);
    uint64_t *text = mm_pte(root, USER_CODE, MP_U, true);
    uint64_t *data = mm_pte(root, USER_STACK, MP_U, true);
    if (!text || !data) {
        release_tables(root, 4, 256);
        pmm_release(code);
        pmm_release(stack);
        return false;
    }
    memset(phys_ptr(code), 0, PAGE_SIZE);
    memcpy(phys_ptr(code), program, length);
    memset(phys_ptr(stack), 0, PAGE_SIZE);
    *text = code | MP_P | MP_U;
    *data = stack | MP_P | MP_U | MP_W;

    unsigned tid = sched_user(root, USER_CODE, USER_STACK + PAGE_SIZE - 8);
    if (tid)
        while (!sched_exited(tid))
            sched_yield();
    release_tables(root, 4, 256);
    return tid != 0;
}

bool user_test(void)
{
    valid_write = invalid_write = yielded = exited = false;
    return run_user(user_demo_start, (size_t)(user_demo_end - user_demo_start)) &&
           valid_write && invalid_write && yielded && exited;
}

bool user_fault_test(void)
{
    return run_user(user_fault_start, (size_t)(user_fault_end - user_fault_start));
}
