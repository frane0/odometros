#include "config.h"
#include "sched.h"
#include "task.h"
#include "timer.h"

struct tcb *sched_current;
struct tcb *sched_next;
uint32_t sched_need_switch;

/**
 * @brief Set the scheduler's current-task pointer.
 *
 * Defined in kernel/task/task.c.
 *
 * @param task Task that should be treated as current. May be NULL.
 */
void task_set_current(struct tcb *task);

/**
 * @brief Restore the first task's trap frame and mret into it.
 *
 * Defined in arch/riscv/context/switch.S. Does not return.
 */
void sched_start_first(void);

static uint8_t rr_cursor;

/**
 * @brief Reset scheduler state before any task is started.
 *
 * Clears the current and next task pointers, the pending-switch flag, and
 * the round-robin cursor. Call after task_init() and before creating tasks.
 */
void sched_init(void)
{
    sched_current = 0;
    sched_next = 0;
    sched_need_switch = 0;
    rr_cursor = 0;
}

/**
 * @brief Report whether a task can be selected by the scheduler.
 *
 * @param task Task to inspect. Must not be NULL.
 * @return Non-zero if the task is TASK_READY or TASK_RUNNING.
 */
static int task_ready(const struct tcb *task)
{
    return task->state == TASK_READY || task->state == TASK_RUNNING;
}

/**
 * @brief Pick the next task using priority and round-robin.
 *
 * First finds the highest priority among ready or running tasks. Then
 * walks the table starting after rr_cursor and returns the first task at
 * that priority. If no task is runnable, returns sched_current.
 *
 * @return Selected TCB, or sched_current if nothing is ready.
 */
static struct tcb *pick_next(void)
{
    uint8_t i;
    uint8_t best_prio = 0;
    uint8_t start;
    struct tcb *best = 0;

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        struct tcb *task = task_get(i);
        if (task_ready(task) && (best == 0 || task->priority > best_prio)) {
            best = task;
            best_prio = task->priority;
        }
    }
    if (best == 0) {
        return sched_current;
    }

    start = (uint8_t)((rr_cursor + 1u) % CONFIG_MAX_TASKS);
    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        uint8_t id = (uint8_t)((start + i) % CONFIG_MAX_TASKS);
        struct tcb *task = task_get(id);
        if (task_ready(task) && task->priority == best_prio) {
            rr_cursor = id;
            return task;
        }
    }
    return best;
}

/**
 * @brief Apply a pending switch to the current and next task states.
 *
 * If sched_need_switch is set, a still-running current task becomes
 * TASK_READY and sched_next becomes TASK_RUNNING. Does nothing when no
 * switch is pending.
 */
void sched_commit_states(void)
{
    if (!sched_need_switch) {
        return;
    }
    if (sched_current != 0 && sched_current->state == TASK_RUNNING) {
        sched_current->state = TASK_READY;
    }
    if (sched_next != 0) {
        sched_next->state = TASK_RUNNING;
    }
}

/**
 * @brief Choose the next task and request a context switch if needed.
 *
 * Runs the priority plus round-robin picker. If the chosen task differs
 * from the current one, sets sched_need_switch and commits task states.
 * The actual register switch happens later in the trap path.
 */
void sched_request(void)
{
    struct tcb *next = pick_next();

    sched_next = next;
    if (next != sched_current) {
        sched_need_switch = 1;
        sched_commit_states();
    }
}

/**
 * @brief Preempt the current task if a higher-priority task is ready.
 *
 * Does nothing when no task is running, or when the best ready task does
 * not have a strictly higher priority than the current task.
 */
void sched_maybe_preempt(void)
{
    struct tcb *next = pick_next();

    if (sched_current == 0) {
        return;
    }
    if (next != 0 && next->priority > sched_current->priority) {
        if (sched_current->state == TASK_RUNNING) {
            sched_current->state = TASK_READY;
        }
        sched_next = next;
        sched_need_switch = 1;
        sched_commit_states();
    }
}

/**
 * @brief Advance delayed tasks and reschedule on a timer tick.
 *
 * Wakes every TASK_BLOCKED task whose wake_tick has been reached, moves a
 * still-running current task back to TASK_READY, then calls sched_request().
 */
void sched_on_tick(void)
{
    uint8_t i;
    uint32_t now = timer_ticks();

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        struct tcb *task = task_get(i);
        if (task->state == TASK_BLOCKED && task->wake_tick != 0 &&
            (int32_t)(now - task->wake_tick) >= 0) {
            task->wake_tick = 0;
            task->state = TASK_READY;
        }
    }

    if (sched_current != 0 && sched_current->state == TASK_RUNNING) {
        sched_current->state = TASK_READY;
    }
    sched_request();
}

/**
 * @brief Select the first runnable task and transfer control to it.
 *
 * Picks the highest-priority ready task, marks it running, and jumps into
 * its saved trap frame. This function does not return.
 */
void sched_start(void)
{
    sched_next = pick_next();
    sched_current = sched_next;
    task_set_current(sched_current);
    if (sched_current != 0) {
        sched_current->state = TASK_RUNNING;
    }
    sched_start_first();
}
