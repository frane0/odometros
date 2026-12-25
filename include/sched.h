#ifndef ODOMETROS_SCHED_H
#define ODOMETROS_SCHED_H

#include "task.h"

void sched_init(void);
void sched_start(void);
void sched_request(void);
void sched_on_tick(void);
void sched_maybe_preempt(void);

extern struct tcb *sched_current;
extern struct tcb *sched_next;
extern uint32_t sched_need_switch;

#endif
