#ifndef DIBUJITOS_SCHED_H
#define DIBUJITOS_SCHED_H
#include "mm.h"

struct irq_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8, rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t vector, error, rip, cs, flags, rsp, ss;
};

enum thread_state { T_UNUSED, T_READY, T_RUNNING, T_BLOCKED, T_EXITED };
struct thread_view {
    unsigned pid, tid, cpu;
    enum thread_state state;
    uint64_t ticks, wait, response, turnaround;
    char name[20];
};

void sched_init(bool bios);
void sched_start(void);
void sched_yield(void);
unsigned sched_cpu(void);
unsigned sched_online(void);
unsigned sched_tid(void);
uint64_t sched_ticks(unsigned cpu);
unsigned sched_spawn(const char *name, void (*entry)(void *), void *arg, int affinity);
unsigned sched_user(paddr_t root, uintptr_t entry, uintptr_t stack);
bool sched_exited(unsigned tid);
bool sched_command(char *command);
size_t sched_snapshot(struct thread_view *out, size_t cap);
void sched_block_locked(unsigned *lock, uint64_t flags);
void sched_wake(unsigned tid);
unsigned sched_make_pcb(void);
unsigned sched_thread(unsigned pid, const char *name, void (*entry)(void *), void *arg, int affinity);
void telemetry_switch(unsigned cpu, unsigned from, unsigned to, uint64_t tick);
void telemetry_edge(unsigned from, unsigned to, bool active);
struct wait_edge { unsigned waiter, owner; };
size_t sync_snapshot(struct wait_edge *out, size_t capacity);
bool sync_command(char *command);
bool user_test(void);
bool user_fault_test(void);
bool segment_test(void);
bool user_syscall(struct irq_frame *frame);
#endif
