#include "sched.h"

enum { WAITERS = 24, ITEMS = 128 };
struct queue { unsigned tids[WAITERS]; unsigned count; };
struct mutex { unsigned owner, rank; struct queue queue; };
struct semaphore { unsigned count; struct queue queue; };

static unsigned sync_lock;
static struct wait_edge graph[WAITERS];
static struct mutex demo_mutex, left = {.rank = 1}, right = {.rank = 2};
static struct semaphore empty, full;
static unsigned arrivals;
static unsigned pair_gate, deadlock_gate;
static bool sync_unfinished;

static bool await_start(unsigned *gate)
{
    unsigned state;
    while (!(state = __atomic_load_n(gate, __ATOMIC_ACQUIRE)))
        sched_yield();
    return state == 1;
}
static unsigned canceled, progressed, counter, put_at, take_at, seen[ITEMS];
static unsigned ring[8], lab_ids[2], consumed;

static void enqueue(struct queue *queue, unsigned tid)
{
    for (unsigned i = 0; i < queue->count; ++i)
        if (queue->tids[i] == tid)
            return;
    if (queue->count == WAITERS)
        panic("wait queue full");
    queue->tids[queue->count++] = tid;
}

static void dequeue(struct queue *queue, unsigned tid)
{
    for (unsigned i = 0; i < queue->count; ++i) {
        if (queue->tids[i] != tid)
            continue;
        for (unsigned j = i + 1; j < queue->count; ++j)
            queue->tids[j - 1] = queue->tids[j];
        --queue->count;
        return;
    }
}

static void set_edge(unsigned waiter, unsigned owner)
{
    size_t slot = WAITERS;
    for (size_t i = 0; i < WAITERS; ++i) {
        if (graph[i].waiter == waiter) {
            slot = i;
            break;
        }
        if (!graph[i].waiter && slot == WAITERS)
            slot = i;
    }
    if (slot == WAITERS)
        panic("wait graph capacity");
    if (graph[slot].owner == owner)
        return;
    if (graph[slot].owner)
        telemetry_edge(waiter, graph[slot].owner, false);
    graph[slot] = (struct wait_edge){owner ? waiter : 0, owner};
    if (owner)
        telemetry_edge(waiter, owner, true);
}

static bool mutex_lock(struct mutex *mutex, unsigned held_rank, bool allow_inversion)
{
    if (!allow_inversion && held_rank && held_rank >= mutex->rank)
        return false;
    unsigned tid = sched_tid();
    for (;;) {
        uint64_t irq = spin_lock(&sync_lock);
        if (canceled == tid) {
            dequeue(&mutex->queue, tid);
            set_edge(tid, 0);
            spin_unlock(&sync_lock, irq);
            return false;
        }
        if (!mutex->owner) {
            mutex->owner = tid;
            dequeue(&mutex->queue, tid);
            set_edge(tid, 0);
            for (unsigned i = 0; i < mutex->queue.count; ++i)
                set_edge(mutex->queue.tids[i], tid);
            spin_unlock(&sync_lock, irq);
            return true;
        }
        enqueue(&mutex->queue, tid);
        set_edge(tid, mutex->owner);
        sched_block_locked(&sync_lock, irq);
    }
}

static void mutex_unlock(struct mutex *mutex)
{
    uint64_t irq = spin_lock(&sync_lock);
    if (mutex->owner != sched_tid())
        panic("mutex owner");
    mutex->owner = 0;
    for (unsigned i = 0; i < mutex->queue.count; ++i) {
        unsigned tid = mutex->queue.tids[i];
        set_edge(tid, 0);
        sched_wake(tid);
    }
    spin_unlock(&sync_lock, irq);
}

static void sem_wait(struct semaphore *sem)
{
    unsigned tid = sched_tid();
    for (;;) {
        uint64_t irq = spin_lock(&sync_lock);
        if (sem->count) {
            --sem->count;
            dequeue(&sem->queue, tid);
            spin_unlock(&sync_lock, irq);
            return;
        }
        enqueue(&sem->queue, tid);
        sched_block_locked(&sync_lock, irq);
    }
}

static void sem_post(struct semaphore *sem)
{
    uint64_t irq = spin_lock(&sync_lock);
    ++sem->count;
    if (sem->queue.count)
        sched_wake(sem->queue.tids[0]);
    spin_unlock(&sync_lock, irq);
}

static void counter_worker(void *argument)
{
    (void)argument;
    for (unsigned i = 0; i < 200; ++i) {
        if (!mutex_lock(&demo_mutex, 0, false))
            panic("counter mutex canceled");
        ++counter;
        if (i % 37 == 0)
            sched_yield();
        mutex_unlock(&demo_mutex);
    }
}

static void producer(void *arg)
{
    (void)arg;
    if (!await_start(&pair_gate))
        return;
    for (unsigned i = 0; i < ITEMS; ++i) {
        sem_wait(&empty);
        ring[put_at++ % 8] = i;
        sem_post(&full);
    }
}

static void consumer(void *arg)
{
    (void)arg;
    if (!await_start(&pair_gate))
        return;
    for (unsigned i = 0; i < ITEMS; ++i) {
        sem_wait(&full);
        unsigned item = ring[take_at++ % 8];
        if (item < ITEMS)
            ++seen[item];
        ++consumed;
        sem_post(&empty);
    }
}

static bool join(unsigned tid)
{
    if (!tid)
        return false;
    uint64_t start = sched_ticks(0);
    while (!sched_exited(tid)) {
        if (sched_ticks(0) - start > 500)
            return false;
        sched_yield();
    }
    return true;
}

static bool sync_demo(void)
{
    if (sync_unfinished) {
        puts("sync demo: prueba previa incompleta; reinicie el invitado\n");
        return false;
    }
    unsigned ids[4], pid = sched_make_pcb();
    counter = 0;
    for (unsigned i = 0; i < 4; ++i)
        ids[i] = sched_thread(pid, "contador", counter_worker, NULL, -1);
    bool ok = true;
    for (unsigned i = 0; i < 4; ++i) {
        bool done = ids[i] && join(ids[i]);
        sync_unfinished |= ids[i] && !done;
        ok &= done;
    }
    if (!ok)
        return false;
    empty = (struct semaphore){.count = 8};
    full = (struct semaphore){0};
    put_at = take_at = consumed = 0;
    memset(seen, 0, sizeof(seen));
    __atomic_store_n(&pair_gate, 0, __ATOMIC_RELAXED);
    unsigned produce = sched_spawn("productor", producer, NULL, -1);
    unsigned consume = sched_spawn("consumidor", consumer, NULL, -1);
    __atomic_store_n(&pair_gate, produce && consume ? 1 : 2, __ATOMIC_RELEASE);
    bool producer_done = join(produce);
    bool consumer_done = join(consume);
    sync_unfinished = (produce && !producer_done) || (consume && !consumer_done);
    if (!producer_done || !consumer_done)
        return false;
    ok = counter == 800 && consumed == ITEMS;
    for (unsigned i = 0; i < ITEMS; ++i)
        ok = ok && seen[i] == 1;
    puts("mutex total=");
    print_uint(counter);
    puts(" productor-consumidor=");
    print_uint(consumed);
    puts("\n");
    return ok;
}

static bool visit(const struct wait_edge *copy, unsigned i, uint8_t *color, unsigned *victim)
{
    if (color[i] == 1) {
        *victim = copy[i].waiter;
        return true;
    }
    if (color[i] == 2 || !copy[i].waiter)
        return false;
    color[i] = 1;
    for (unsigned j = 0; j < WAITERS; ++j)
        if (copy[j].waiter == copy[i].owner && visit(copy, j, color, victim))
            return true;
    color[i] = 2;
    return false;
}

size_t sync_snapshot(struct wait_edge *out, size_t capacity)
{
    uint64_t irq = spin_lock(&sync_lock);
    size_t count = 0;
    for (size_t i = 0; i < WAITERS && count < capacity; ++i)
        if (graph[i].waiter)
            out[count++] = graph[i];
    spin_unlock(&sync_lock, irq);
    return count;
}

static unsigned scan(bool print)
{
    struct wait_edge copy[WAITERS];
    uint64_t irq = spin_lock(&sync_lock);
    memcpy(copy, graph, sizeof(copy));
    spin_unlock(&sync_lock, irq);
    unsigned victim = 0;
    uint8_t color[WAITERS] = {0};
    for (unsigned i = 0; i < WAITERS && !victim; ++i)
        visit(copy, i, color, &victim);
    if (print) {
        for (unsigned i = 0; i < WAITERS; ++i) {
            if (!copy[i].waiter)
                continue;
            print_uint(copy[i].waiter);
            puts(" -> ");
            print_uint(copy[i].owner);
            puts("\n");
        }
        puts(victim ? "ciclo detectado\n" : "sin ciclo\n");
    }
    return victim;
}

static void deadlocked(void *argument)
{
    if (!await_start(&deadlock_gate))
        return;
    bool reverse = argument != NULL;
    struct mutex *first = reverse ? &right : &left;
    struct mutex *second = reverse ? &left : &right;
    if (!mutex_lock(first, 0, false))
        return;
    __atomic_add_fetch(&arrivals, 1, __ATOMIC_RELEASE);
    while (__atomic_load_n(&arrivals, __ATOMIC_ACQUIRE) < 2)
        sched_yield();
    if (mutex_lock(second, first->rank, true)) {
        __atomic_add_fetch(&progressed, 1, __ATOMIC_RELAXED);
        mutex_unlock(second);
    }
    mutex_unlock(first);
}

bool sync_command(char *command)
{
    if (strcmp(command, "sync demo") == 0) {
        puts(sync_demo() ? "PASS sync\n" : "FAIL sync\n");
    } else if (strcmp(command, "deadlock demo") == 0) {
        if (lab_ids[0] || lab_ids[1]) {
            puts("Recupera el laboratorio antes de repetir.\n");
            return true;
        }
        __atomic_store_n(&arrivals, 0, __ATOMIC_RELAXED);
        progressed = 0;
        __atomic_store_n(&deadlock_gate, 0, __ATOMIC_RELAXED);
        lab_ids[0] = sched_spawn("lock-ab", deadlocked, NULL, -1);
        lab_ids[1] = sched_spawn("lock-ba", deadlocked, (void *)1, -1);
        bool ready = lab_ids[0] && lab_ids[1];
        __atomic_store_n(&deadlock_gate, ready ? 1 : 2, __ATOMIC_RELEASE);
        if (!ready) {
            for (unsigned i = 0; i < 2; ++i)
                if (lab_ids[i] && join(lab_ids[i]))
                    lab_ids[i] = 0;
            puts("FAIL deadlock: faltan plazas para dos hilos\n");
            return true;
        }
        uint64_t start = sched_ticks(0);
        while (!scan(false) && sched_ticks(0) - start < 100)
            sched_yield();
        scan(true);
    } else if (strcmp(command, "deadlock scan") == 0) {
        scan(true);
    } else if (strcmp(command, "deadlock recover") == 0) {
        unsigned victim = scan(false);
        if (!victim || (victim != lab_ids[0] && victim != lab_ids[1])) {
            puts("Sin víctima recuperable.\n");
            return true;
        }
        uint64_t irq = spin_lock(&sync_lock);
        canceled = victim;
        sched_wake(victim);
        spin_unlock(&sync_lock, irq);
        bool first = join(lab_ids[0]), second = join(lab_ids[1]);
        bool ok = first && second && progressed == 1 && !scan(false);
        if (ok) {
            canceled = 0;
            lab_ids[0] = lab_ids[1] = 0;
        }
        puts(ok ? "PASS deadlock recover\n" : "FAIL deadlock recover\n");
    } else if (strcmp(command, "deadlock order") == 0) {
        puts(mutex_lock(&left, right.rank, false) ? "FAIL lock order\n" : "PASS lock order\n");
    } else {
        return false;
    }
    return true;
}
