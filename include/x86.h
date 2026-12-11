#ifndef DIBUJITOS_X86_H
#define DIBUJITOS_X86_H

#include "sched.h"
enum { IRQ_TIMER = 32, IRQ_YIELD = 129 };

void x86_init(void);
void x86_cpu_init(unsigned cpu);
unsigned x86_cpu_id(void);
void x86_timer(uint32_t count);
void x86_ack(void);
void x86_rsp0(unsigned cpu, uintptr_t stack);
void x86_calibrate(void);
#endif
