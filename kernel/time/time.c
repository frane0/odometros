#include "sched.h"
#include "task.h"
#include "time.h"
#include "timer.h"

/**
 * @brief Return the kernel tick count.
 *
 * @return Current value of timer_ticks().
 */
uint32_t time_ticks(void)
{
    return timer_ticks();
}

/**
 * @brief Block the current task for a number of ticks.
 *
 * A delay of 0 yields instead of blocking. Otherwise the current task is
 * marked TASK_BLOCKED with wake_tick = now + ticks, a reschedule is
 * requested, and an ecall enters the trap path so another task can run.
 *
 * @param ticks Number of kernel ticks to wait. 0 means yield.
 */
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
