#include "sched.h"
#include "task.h"
#include "time.h"
#include "timer.h"

/**
 * @brief Kernel-side tick read used by the syscall handler.
 *
 * @return Current software tick count.
 */
uint32_t time_ticks_now(void)
{
    return timer_ticks();
}

/**
 * @brief Kernel-side delay used by the syscall handler.
 *
 * A delay of 0 yields. Otherwise the current task is marked TASK_BLOCKED
 * with wake_tick = now + ticks and a reschedule is requested.
 *
 * @param ticks Number of kernel ticks to wait. 0 means yield.
 */
void time_delay_now(uint32_t ticks)
{
    struct tcb *self = task_current();

    if (ticks == 0) {
        task_yield_now();
        return;
    }
    if (self != 0) {
        self->wake_tick = time_ticks_now() + ticks;
        self->state = TASK_BLOCKED;
    }
    sched_request();
}
