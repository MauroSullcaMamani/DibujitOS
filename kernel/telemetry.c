#include "sched.h"

enum { CAPACITY = 128 };
enum event_kind { SWITCH, WAIT_EDGE };
struct event {
    enum event_kind kind;
    uint64_t tick, seq;
    unsigned cpu, from, to;
    bool active;
};
static struct event queue[CAPACITY], pending[CAPACITY];
static unsigned used, lock;
static uint64_t seq, dropped, last;

static void enqueue(struct event event)
{
    uint64_t flags = spin_lock(&lock);
    event.seq = ++seq;
    if (used < CAPACITY)
        queue[used++] = event;
    else
        ++dropped;
    spin_unlock(&lock, flags);
}

void telemetry_switch(unsigned cpu, unsigned from, unsigned to, uint64_t tick)
{
    enqueue((struct event){.kind = SWITCH, .cpu = cpu, .from = from, .to = to, .tick = tick});
}

void telemetry_edge(unsigned from, unsigned to, bool active)
{
    enqueue((struct event){.kind = WAIT_EDGE, .from = from, .to = to, .active = active,
                           .tick = sched_ticks(0), .cpu = sched_cpu()});
}

static void aux(const char *text)
{
    while (*text)
        serial_aux(*text++);
}

static void num(uint64_t value)
{
    char digits[20];
    unsigned n = 0;
    do {
        digits[n++] = '0' + value % 10;
        value /= 10;
    } while (value);
    while (n)
        serial_aux(digits[--n]);
}

static void header(uint64_t id, uint64_t tick, unsigned cpu)
{
    aux("{\"v\":1,\"seq\":");
    num(id);
    aux(",\"tick\":");
    num(tick);
    aux(",\"cpu\":");
    num(cpu);
}

void telemetry_flush(void)
{
    uint64_t tick = sched_ticks(0);
    if (tick - last < 20)
        return;
    last = tick;
    uint64_t flags = spin_lock(&lock);
    unsigned count = used;
    uint64_t lost = dropped;
    uint64_t snapshot = ++seq;
    memcpy(pending, queue, count * sizeof(*queue));
    used = 0;
    spin_unlock(&lock, flags);
    for (unsigned i = 0; i < count; ++i) {
        struct event *event = &pending[i];
        header(event->seq, event->tick, event->cpu);
        aux(event->kind == SWITCH ? ",\"type\":\"switch\",\"from\":" :
                                    ",\"type\":\"wait\",\"from\":");
        num(event->from);
        aux(",\"to\":");
        num(event->to);
        if (event->kind == WAIT_EDGE)
            aux(event->active ? ",\"active\":true" : ",\"active\":false");
        aux("}\n");
    }

    uint64_t total, free;
    mm_snapshot(&total, &free);
    header(snapshot, tick, 0);
    aux(",\"type\":\"snapshot\",\"frames\":");
    num(total);
    aux(",\"free\":");
    num(free);
    aux(",\"dropped\":");
    num(lost);
    aux(",\"ticks\":[");
    for (unsigned i = 0; i < sched_online(); ++i) {
        if (i)
            aux(",");
        num(sched_ticks(i));
    }
    aux("],\"edges\":[");
    struct wait_edge edges[24];
    size_t edge_count = sync_snapshot(edges, sizeof(edges) / sizeof(*edges));
    for (size_t i = 0; i < edge_count; ++i) {
        if (i)
            aux(",");
        aux("[");
        num(edges[i].waiter);
        aux(",");
        num(edges[i].owner);
        aux("]");
    }
    aux("]}\n");
}
