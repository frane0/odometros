#include "sched.h"
#include "task.h"
#include "time.h"
#include "timer.h"

uint32_t time_ticks(void)
{
    return timer_ticks();
}

void time_delay(uint32_t ticks)
{
    struct tcb *self = task_current();

    if (ticks == 0) {
        task_yield();
        return;
    }
    if (self != 0) {
        self->wake_tick = time_ticks() + ticks;
        self->state = TASK_BLOCKED;
    }
    sched_request();
    __asm__ volatile ("ecall");
}
