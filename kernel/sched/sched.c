#include "config.h"
#include "sched.h"
#include "task.h"
#include "timer.h"

struct tcb *sched_current;
struct tcb *sched_next;
uint32_t sched_need_switch;

void task_set_current(struct tcb *task);
void sched_start_first(void);

static uint8_t rr_cursor;

void sched_init(void)
{
    sched_current = 0;
    sched_next = 0;
    sched_need_switch = 0;
    rr_cursor = 0;
}

static int task_ready(const struct tcb *task)
{
    return task->state == TASK_READY || task->state == TASK_RUNNING;
}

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

void sched_request(void)
{
    struct tcb *next = pick_next();

    sched_next = next;
    if (next != sched_current) {
        sched_need_switch = 1;
        sched_commit_states();
    }
}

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
