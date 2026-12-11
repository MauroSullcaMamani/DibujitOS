#include "x86.h"

enum { THREAD_LIMIT = 48, STACK_SIZE = 16384, QUANTUM = 5 };
enum policy { RR, FCFS, PRIORITY, SJF };

struct pcb { unsigned pid, ppid; paddr_t root; };
struct thread {
    struct pcb *owner;
    struct irq_frame *frame;
    void (*entry)(void *);
    void *arg;
    unsigned tid, cpu, priority, burst;
    int affinity;
    enum thread_state state, pending;
    uint64_t ready_order, ready_since, created, first, ended, ticks, wait;
    char name[20];
};
struct cpu {
    unsigned id;
    struct thread *current;
    struct thread idle;
    uint64_t ticks;
    unsigned quantum;
    bool online;
    _Alignas(16) uint8_t irq_stack[STACK_SIZE];
};

static struct pcb processes[THREAD_LIMIT];
static struct thread threads[THREAD_LIMIT];
static _Alignas(16) uint8_t stacks[THREAD_LIMIT][STACK_SIZE];
static struct cpu cpus[MAX_CPUS];
static _Alignas(16) uint8_t idle_stacks[MAX_CPUS][STACK_SIZE];
static unsigned cpu_count, sched_lock, next_pid = 1, next_tid = 1;
static uint64_t sequence, timer_preemptions;
static enum policy policy;

unsigned sched_cpu(void)
{
    unsigned id = x86_cpu_id();
    for (unsigned i = 0; i < cpu_count; ++i)
        if (cpus[i].id == id)
            return i;
    panic("unknown APIC ID");
}

static struct thread *current_thread(void)
{
    uint64_t flags = irq_save();
    struct thread *self = cpus[sched_cpu()].current;
    irq_restore(flags);
    return self;
}

unsigned sched_tid(void) { return current_thread()->tid; }
unsigned sched_online(void) { return cpu_count; }

uint64_t sched_ticks(unsigned cpu)
{
    return cpu < cpu_count ? __atomic_load_n(&cpus[cpu].ticks, __ATOMIC_RELAXED) : 0;
}

static _Noreturn void idle_loop(void)
{
    for (;;)
        halt_cpu();
}

static void ap_entry(void)
{
    unsigned index = sched_cpu();
    x86_cpu_init(index);
    cpus[index].current = &cpus[index].idle;
    x86_timer(0);
    __atomic_store_n(&cpus[index].online, true, __ATOMIC_RELEASE);
    irq_on();
    for (;;)
        halt_cpu();
}

void sched_init(bool bios)
{
    x86_init();
    unsigned ids[MAX_CPUS];
    cpu_count = bios ? 0 : (unsigned)limine_cpu_ids(ids, MAX_CPUS);
    if (!cpu_count) {
        cpu_count = 1;
        ids[0] = x86_cpu_id();
    }
    for (unsigned i = 0; i < cpu_count; ++i) {
        cpus[i].id = ids[i];
        uintptr_t top = (uintptr_t)&idle_stacks[i][STACK_SIZE] - 8;
        cpus[i].idle.frame = (struct irq_frame *)top - 1;
        *cpus[i].idle.frame = (struct irq_frame){
            .rip = (uintptr_t)idle_loop, .cs = 8, .ss = 16, .flags = 0x202, .rsp = top,
        };
    }
    x86_cpu_init(0);
    x86_calibrate();

    processes[0] = (struct pcb){.pid = next_pid++, .root = mm_root()};
    struct thread *shell = &threads[0];
    *shell = (struct thread){.owner = &processes[0], .tid = next_tid++, .affinity = 0,
                            .state = T_RUNNING, .burst = UINT32_MAX, .name = "shell"};
    cpus[0].current = shell;
    cpus[0].online = true;
    if (!bios)
        limine_start_aps(ap_entry);
    for (unsigned i = 1; i < cpu_count; ++i) {
        unsigned loops = 0;
        while (!__atomic_load_n(&cpus[i].online, __ATOMIC_ACQUIRE))
            if (++loops == 200000000)
                panic("AP startup timeout");
    }
}

void sched_start(void)
{
    x86_timer(0);
    irq_on();
}

uintptr_t irq_stack(void)
{
    struct cpu *cpu = &cpus[sched_cpu()];
    return (uintptr_t)(cpu->irq_stack + sizeof(cpu->irq_stack));
}

void sched_yield(void) { __asm__ volatile("int $0x81" : : : "memory"); }

static _Noreturn void thread_start(void)
{
    struct thread *self = current_thread();
    self->entry(self->arg);
    irq_off();
    self->pending = T_EXITED;
    sched_yield();
    panic("exited thread resumed");
}

static void mark_ready(struct thread *thread, uint64_t now)
{
    thread->state = T_READY;
    thread->ready_since = now;
    thread->ready_order = ++sequence;
}

static bool preferred(const struct thread *candidate, const struct thread *best, uint64_t now)
{
    if (!best)
        return true;
    if (policy == PRIORITY) {
        uint64_t a = candidate->priority + (now - candidate->ready_since) / 10;
        uint64_t b = best->priority + (now - best->ready_since) / 10;
        if (a != b)
            return a > b;
    }
    if (policy == SJF && candidate->burst != best->burst)
        return candidate->burst < best->burst;
    return candidate->ready_order < best->ready_order;
}

static struct irq_frame *dispatch(unsigned index, struct irq_frame *frame, bool timer)
{
    struct cpu *cpu = &cpus[index];
    uint64_t irq = spin_lock(&sched_lock);
    struct thread *old = cpu->current;
    uint64_t now = sched_ticks(0);
    if (timer) {
        if (old->tid)
            __atomic_add_fetch(&old->ticks, 1, __ATOMIC_RELAXED);
        if (old->tid && (policy != RR || ++cpu->quantum < QUANTUM)) {
            spin_unlock(&sched_lock, irq);
            return frame;
        }
    }

    old->frame = frame;
    if (old->tid) {
        if (old->pending == T_EXITED) {
            old->state = T_EXITED;
            old->ended = now;
        } else if (old->pending == T_BLOCKED) {
            old->state = T_BLOCKED;
        } else {
            mark_ready(old, now);
        }
        old->pending = T_UNUSED;
    }

    struct thread *next = NULL;
    for (size_t i = 0; i < THREAD_LIMIT; ++i) {
        struct thread *candidate = &threads[i];
        if (candidate->state == T_READY &&
            (candidate->affinity < 0 || (unsigned)candidate->affinity == index) &&
            preferred(candidate, next, now))
            next = candidate;
    }
    if (!next)
        next = &cpu->idle;

    if (next->tid) {
        next->state = T_RUNNING;
        next->cpu = index;
        next->wait += now - next->ready_since;
        if (!next->first)
            next->first = now + 1;
    }
    cpu->quantum = 0;
    cpu->current = next;
    if (old != next) {
        x86_rsp0(index, next == &cpu->idle || next == &threads[0]
                     ? 0 : (uintptr_t)&stacks[next - threads][STACK_SIZE]);
        paddr_t before = old->owner ? old->owner->root : mm_root();
        paddr_t after = next->owner ? next->owner->root : mm_root();
        if (before != after)
            __asm__ volatile("mov %0,%%cr3" : : "r"(after) : "memory");
        if (timer && old->tid)
            ++timer_preemptions;
        telemetry_switch(index, old->tid, next->tid, now);
    }
    struct irq_frame *result = next->frame;
    spin_unlock(&sched_lock, irq);
    return result;
}

struct irq_frame *irq_dispatch(struct irq_frame *frame)
{
    unsigned index = sched_cpu();
    switch (frame->vector) {
    case 14: {
        uintptr_t address;
        __asm__ volatile("mov %%cr2,%0" : "=r"(address));
        if (mm_fault(address, frame->error))
            return frame;
        if ((frame->cs & 3) == 3) {
            cpus[index].current->pending = T_EXITED;
            return dispatch(index, frame, false);
        }
        puts("FAULT CR2=");
        print_hex(address);
        puts("\n");
        break;
    }
    case IRQ_TIMER:
        __atomic_add_fetch(&cpus[index].ticks, 1, __ATOMIC_RELAXED);
        x86_ack();
        return dispatch(index, frame, true);
    case IRQ_YIELD:
        return dispatch(index, frame, false);
    case 128:
        if (user_syscall(frame)) {
            if (frame->rax == 2)
                cpus[index].current->pending = T_EXITED;
            frame->rax = 0;
            return dispatch(index, frame, false);
        }
        return frame;
    case 255:
        return frame;
    default:
        break;
    }
    if ((frame->cs & 3) == 3 && frame->vector < 32 &&
        frame->vector != 2 && frame->vector != 8 && frame->vector != 18) {
        puts("USER FAULT vector=");
        print_uint(frame->vector);
        puts("\n");
        cpus[index].current->pending = T_EXITED;
        return dispatch(index, frame, false);
    }
    puts("IRQ vector=");
    print_uint(frame->vector);
    puts(" RIP=");
    print_hex(frame->rip);
    puts(" error=");
    print_hex(frame->error);
    puts("\n");
    panic("unhandled interrupt");
}

static struct pcb *allocate_pcb(paddr_t root)
{
    for (unsigned i = 0; i < THREAD_LIMIT; ++i) {
        if (!processes[i].pid) {
            processes[i] = (struct pcb){.pid = next_pid++, .ppid = 1, .root = root};
            return &processes[i];
        }
    }
    /* Reclaim a PCB only when all its threads have exited. */
    for (unsigned i = 1; i < THREAD_LIMIT; ++i) {
        bool live = false;
        for (unsigned j = 0; j < THREAD_LIMIT; ++j)
            if (threads[j].owner == &processes[i] && threads[j].state != T_EXITED)
                live = true;
        if (!live) {
            for (unsigned j = 0; j < THREAD_LIMIT; ++j)
                if (threads[j].owner == &processes[i])
                    threads[j].owner = NULL;
            processes[i] = (struct pcb){.pid = next_pid++, .ppid = 1, .root = root};
            return &processes[i];
        }
    }
    return NULL;
}

unsigned sched_make_pcb(void)
{
    uint64_t irq = spin_lock(&sched_lock);
    struct pcb *process = allocate_pcb(mm_root());
    unsigned pid = process ? process->pid : 0;
    spin_unlock(&sched_lock, irq);
    return pid;
}

static unsigned create_thread(struct pcb *process, const char *name, void (*entry)(void *),
                              void *arg, int affinity, uintptr_t user_entry, uintptr_t user_stack,
                              unsigned priority, unsigned burst)
{
    if (!process || affinity < -1 || affinity >= (int)cpu_count)
        return 0;
    for (unsigned i = 1; i < THREAD_LIMIT; ++i) {
        struct thread *thread = &threads[i];
        if (thread->state != T_UNUSED && thread->state != T_EXITED)
            continue;
        *thread = (struct thread){.owner = process, .tid = next_tid++, .affinity = affinity,
                                 .created = sched_ticks(0), .entry = entry, .arg = arg,
                                 .priority = priority, .burst = burst};
        size_t length = strlen(name);
        memcpy(thread->name, name, length < sizeof(thread->name) ? length : sizeof(thread->name) - 1);
        uintptr_t top = (uintptr_t)&stacks[i][STACK_SIZE] - 8;
        thread->frame = (struct irq_frame *)top - 1;
        *thread->frame = (struct irq_frame){.cs = user_entry ? 35 : 8, .ss = user_entry ? 27 : 16,
            .rip = user_entry ? user_entry : (uintptr_t)thread_start,
            .rsp = user_entry ? user_stack : top, .flags = 0x202};
        mark_ready(thread, thread->created);
        return thread->tid;
    }
    return 0;
}

unsigned sched_thread(unsigned pid, const char *name, void (*entry)(void *), void *arg, int affinity)
{
    uint64_t irq = spin_lock(&sched_lock);
    unsigned tid = 0;
    for (unsigned i = 0; i < THREAD_LIMIT; ++i)
        if (processes[i].pid == pid && pid) {
            tid = create_thread(&processes[i], name, entry, arg, affinity, 0, 0, 1, 5);
            break;
        }
    spin_unlock(&sched_lock, irq);
    return tid;
}

unsigned sched_spawn(const char *name, void (*entry)(void *), void *arg, int affinity)
{
    return sched_thread(sched_make_pcb(), name, entry, arg, affinity);
}

unsigned sched_user(paddr_t root, uintptr_t entry, uintptr_t stack)
{
    uint64_t irq = spin_lock(&sched_lock);
    unsigned tid = create_thread(allocate_pcb(root), "ring3", NULL, NULL, 0, entry, stack, 1, 5);
    spin_unlock(&sched_lock, irq);
    return tid;
}

bool sched_exited(unsigned tid)
{
    uint64_t irq = spin_lock(&sched_lock);
    bool found = false;
    for (unsigned i = 1; i < THREAD_LIMIT; ++i)
        if (threads[i].tid == tid && threads[i].state == T_EXITED)
            found = true;
    spin_unlock(&sched_lock, irq);
    return found;
}

void sched_block_locked(unsigned *lock, uint64_t flags)
{
    uint64_t irq = spin_lock(&sched_lock);
    cpus[sched_cpu()].current->pending = T_BLOCKED;
    spin_unlock(&sched_lock, irq);
    __atomic_store_n(lock, 0, __ATOMIC_RELEASE);
    sched_yield();
    irq_restore(flags);
}

void sched_wake(unsigned tid)
{
    uint64_t irq = spin_lock(&sched_lock);
    for (unsigned i = 1; i < THREAD_LIMIT; ++i) {
        struct thread *thread = &threads[i];
        if (thread->tid != tid)
            continue;
        if (thread->state == T_BLOCKED)
            mark_ready(thread, sched_ticks(0));
        else if (thread->state == T_RUNNING && thread->pending == T_BLOCKED)
            thread->pending = T_UNUSED;
        break;
    }
    spin_unlock(&sched_lock, irq);
}

size_t sched_snapshot(struct thread_view *out, size_t capacity)
{
    size_t count = 0;
    uint64_t irq = spin_lock(&sched_lock);
    for (unsigned i = 0; i < THREAD_LIMIT && count < capacity; ++i) {
        struct thread *t = &threads[i];
        if (t->state == T_UNUSED)
            continue;
        struct thread_view *view = &out[count++];
        *view = (struct thread_view){.pid = t->owner ? t->owner->pid : 0, .tid = t->tid,
            .cpu = t->cpu, .state = t->state, .ticks = t->ticks, .wait = t->wait,
            .response = t->first ? t->first - 1 - t->created : 0,
            .turnaround = t->ended ? t->ended - t->created : 0};
        memcpy(view->name, t->name, sizeof(view->name));
    }
    spin_unlock(&sched_lock, irq);
    return count;
}

static void worker(void *argument)
{
    unsigned runtime = (unsigned)(uintptr_t)argument;
    const struct thread *self = current_thread();
    while (__atomic_load_n(&self->ticks, __ATOMIC_RELAXED) < runtime)
        pause_cpu();
}

static unsigned spawn_work(unsigned burst, unsigned priority)
{
    uint64_t irq = spin_lock(&sched_lock);
    unsigned tid = create_thread(allocate_pcb(mm_root()), "worker", worker,
                                 (void *)(uintptr_t)burst, -1, 0, 0, priority, burst);
    spin_unlock(&sched_lock, irq);
    return tid;
}

static unsigned active, peak;
static void bench_worker(void *argument)
{
    unsigned index = (unsigned)(uintptr_t)argument;
    if (sched_cpu() != index)
        panic("worker affinity");
    unsigned parallel = __atomic_add_fetch(&active, 1, __ATOMIC_ACQ_REL);
    unsigned seen = __atomic_load_n(&peak, __ATOMIC_RELAXED);
    while (parallel > seen && !__atomic_compare_exchange_n(&peak, &seen, parallel, false,
                                                           __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {}
    uint64_t start = sched_ticks(index);
    while (sched_ticks(index) - start < 20)
        pause_cpu();
    __atomic_sub_fetch(&active, 1, __ATOMIC_ACQ_REL);
}

static unsigned fcfs_index, fcfs_log[4];

static void fcfs_worker(void *arg)
{
    unsigned id = (unsigned)(uintptr_t)arg;
    fcfs_log[fcfs_index++] = id;
    uint64_t start = sched_ticks(0);
    while (sched_ticks(0) - start < 8)
        pause_cpu();
    fcfs_log[fcfs_index++] = id;
}

static void test_fcfs(void)
{
    uint64_t irq = spin_lock(&sched_lock);
    enum policy original = policy;
    policy = FCFS;
    spin_unlock(&sched_lock, irq);
    fcfs_index = 0;
    unsigned a = sched_spawn("fcfs-1", fcfs_worker, (void *)1, 0);
    unsigned b = sched_spawn("fcfs-2", fcfs_worker, (void *)2, 0);
    if (a && b)
        while (!sched_exited(a) || !sched_exited(b))
            sched_yield();
    irq = spin_lock(&sched_lock);
    policy = original;
    spin_unlock(&sched_lock, irq);
    puts(a && b && fcfs_index == 4 && fcfs_log[0] == 1 && fcfs_log[1] == 1 &&
         fcfs_log[2] == 2 && fcfs_log[3] == 2
         ? "PASS FCFS order=1,1,2,2\n" : "FAIL FCFS\n");
}

static void test_bench(void)
{
    unsigned ids[MAX_CPUS];
    peak = 0;
    uint64_t irq = spin_lock(&sched_lock);
    uint64_t preemptions = timer_preemptions;
    enum policy original = policy;
    policy = RR;
    spin_unlock(&sched_lock, irq);
    for (unsigned i = 0; i < cpu_count; ++i)
        ids[i] = sched_spawn("bench", bench_worker, (void *)(uintptr_t)i, (int)i);

    bool ok = true;
    for (unsigned i = 0; i < cpu_count; ++i) {
        if (!ids[i]) {
            ok = false;
            continue;
        }
        while (!sched_exited(ids[i]))
            sched_yield();
    }
    irq = spin_lock(&sched_lock);
    ok = ok && peak == cpu_count && timer_preemptions > preemptions;
    policy = original;
    spin_unlock(&sched_lock, irq);
    puts("workers simultáneos=");
    print_uint(peak);
    puts(ok ? " RR preempt PASS\n" : " RR preempt FAIL\n");
}

static void sched_benchmark(void)
{
    static const char *const names[] = {"rr", "fcfs", "priority", "sjf"};
    static const unsigned bursts[] = {12, 3, 7};
    static const unsigned priorities[] = {1, 1, 4};
    uint64_t flags = spin_lock(&sched_lock);
    enum policy original = policy;
    spin_unlock(&sched_lock, flags);
    bool ok = true;
    for (unsigned mode = RR; mode <= SJF; ++mode) {
        unsigned ids[3];
        flags = spin_lock(&sched_lock);
        policy = (enum policy)mode;
        for (unsigned i = 0; i < 3; ++i)
            ids[i] = create_thread(allocate_pcb(mm_root()), "schedbench", worker,
                                   (void *)(uintptr_t)bursts[i], 0, 0, 0, priorities[i], bursts[i]);
        spin_unlock(&sched_lock, flags);
        for (unsigned i = 0; i < 3; ++i)
            while (ids[i] && !sched_exited(ids[i]))
                sched_yield();
        struct thread_view rows[THREAD_LIMIT];
        size_t count = sched_snapshot(rows, THREAD_LIMIT);
        uint64_t response[3] = {UINT64_MAX, UINT64_MAX, UINT64_MAX};
        for (unsigned i = 0; i < 3; ++i) {
            for (size_t j = 0; ids[i] && j < count; ++j) {
                if (rows[j].tid != ids[i])
                    continue;
                response[i] = rows[j].response;
                puts(names[mode]);
                puts(" job=");
                print_uint(i + 1);
                puts(" wait=");
                print_uint(rows[j].wait);
                puts(" response=");
                print_uint(rows[j].response);
                puts(" turnaround=");
                print_uint(rows[j].turnaround);
                puts("\n");
                ok &= rows[j].state == T_EXITED && rows[j].ticks >= bursts[i];
                break;
            }
            ok &= response[i] != UINT64_MAX;
        }
        unsigned first = mode == SJF ? 1 : mode == PRIORITY ? 2 : 0;
        for (unsigned i = 0; i < 3; ++i)
            if (i != first)
                ok &= response[first] < response[i];
    }
    flags = spin_lock(&sched_lock);
    policy = original;
    spin_unlock(&sched_lock, flags);
    puts(ok ? "PASS schedbench\n" : "FAIL schedbench\n");
}

bool sched_command(char *command)
{
    const char *policies[] = {"rr", "fcfs", "priority", "sjf"};
    if (strcmp(command, "cpuinfo") == 0) {
        puts("CPU online=");
        print_uint(cpu_count);
        puts("\n");
        for (unsigned i = 0; i < cpu_count; ++i) {
            puts("CPU ");
            print_uint(i);
            puts(" ticks=");
            print_uint(sched_ticks(i));
            puts("\n");
        }
    } else if (strcmp(command, "ps") == 0 || strcmp(command, "threads") == 0) {
        struct thread_view rows[THREAD_LIMIT];
        size_t count = sched_snapshot(rows, THREAD_LIMIT);
        puts("PID TID CPU STATE TICKS WAIT RESPONSE TURNAROUND NAME\n");
        static const char *states[] = {"UNUSED", "READY", "RUNNING", "BLOCKED", "EXITED"};
        for (size_t i = 0; i < count; ++i) {
            uint64_t values[] = {rows[i].pid, rows[i].tid, rows[i].cpu};
            for (size_t j = 0; j < 3; ++j) {
                print_uint(values[j]);
                puts(" ");
            }
            puts(states[rows[i].state]);
            uint64_t metrics[] = {rows[i].ticks, rows[i].wait, rows[i].response, rows[i].turnaround};
            for (size_t j = 0; j < 4; ++j) {
                puts(" ");
                print_uint(metrics[j]);
            }
            puts(" ");
            puts(rows[i].name);
            puts("\n");
        }
    } else if (strcmp(command, "spawn") == 0 || strcmp(command, "spawn short") == 0 ||
               strcmp(command, "spawn long") == 0) {
        bool shorter = strcmp(command, "spawn short") == 0;
        puts("spawn TID=");
        print_uint(spawn_work(shorter ? 3 : 12, shorter ? 2 : 1));
        puts("\n");
    } else if (strcmp(command, "schedbench") == 0) {
        sched_benchmark();
    } else if (strcmp(command, "bench") == 0) {
        test_bench();
        test_fcfs();
    } else if (strcmp(command, "sched") == 0) {
        uint64_t irq = spin_lock(&sched_lock);
        enum policy current = policy;
        spin_unlock(&sched_lock, irq);
        puts(policies[current]);
        puts("\n");
    } else if (strlen(command) > 6 && command[0] == 's' && command[1] == 'c' &&
               command[2] == 'h' && command[3] == 'e' && command[4] == 'd' && command[5] == ' ') {
        for (unsigned i = 0; i < 4; ++i)
            if (strcmp(command + 6, policies[i]) == 0) {
                uint64_t irq = spin_lock(&sched_lock);
                policy = (enum policy)i;
                spin_unlock(&sched_lock, irq);
                puts("sched ");
                puts(policies[i]);
                puts("\n");
                return true;
            }
        return false;
    } else {
        return false;
    }
    return true;
}
