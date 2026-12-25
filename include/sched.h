#ifndef ODOMETROS_SCHED_H
#define ODOMETROS_SCHED_H

#include "task.h"

/**
 * @brief Reset scheduler state before any task is started.
 *
 * Clears the current and next task pointers, the pending-switch flag, and
 * the round-robin cursor. Call after task_init() and before creating tasks.
 */
void sched_init(void);

/**
 * @brief Select the first runnable task and transfer control to it.
 *
 * Picks the highest-priority ready task, marks it running, and jumps into
 * its saved trap frame. This function does not return.
 */
void sched_start(void);

/**
 * @brief Choose the next task and request a context switch if needed.
 *
 * Runs the priority plus round-robin picker. If the chosen task differs
 * from the current one, sets sched_need_switch and commits task states.
 * The actual register switch happens later in the trap path.
 */
void sched_request(void);

/**
 * @brief Advance delayed tasks and reschedule on a timer tick.
 *
 * Wakes every TASK_BLOCKED task whose wake_tick has been reached, moves a
 * still-running current task back to TASK_READY, then calls sched_request().
 */
void sched_on_tick(void);

/**
 * @brief Preempt the current task if a higher-priority task is ready.
 *
 * Does nothing when no task is running, or when the best ready task does
 * not have a strictly higher priority than the current task.
 */
void sched_maybe_preempt(void);

/** Currently running task, or NULL before sched_start(). */
extern struct tcb *sched_current;
/** Task selected to run after the next context switch. */
extern struct tcb *sched_next;
/** Non-zero when the trap path must switch from sched_current to sched_next. */
extern uint32_t sched_need_switch;

#endif
