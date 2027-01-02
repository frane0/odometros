#include "config.h"
#include "mutex.h"
#include "sched.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

static struct tcb tasks[CONFIG_MAX_TASKS];
uint8_t user_stacks[CONFIG_MAX_TASKS][CONFIG_TASK_STACK_SIZE]
    __attribute__((section(".ustacks"), aligned(1024)));

/**
 * @brief Build the initial trap frame for a newly created task.
 *
 * Defined in kernel/task/frame.c.
 *
 * @param task Task whose stack and entry fields are already filled in.
 */
void trap_frame_init(struct tcb *task);

/**
 * @brief Return the TCB of the currently running task.
 *
 * @return sched_current, or NULL before the scheduler has started.
 */
struct tcb *task_current(void)
{
    return sched_current;
}

/**
 * @brief Set the scheduler's current-task pointer.
 *
 * Used by sched_start() before the first task is entered. Does not switch
 * stacks by itself.
 *
 * @param task Task that should be treated as current. May be NULL.
 */
void task_set_current(struct tcb *task)
{
    sched_current = task;
}

/**
 * @brief Look up a task by id.
 *
 * @param id Task index previously returned by task_create().
 * @return Pointer to the TCB, or NULL if id is out of range.
 */
struct tcb *task_get(uint8_t id)
{
    if (id >= CONFIG_MAX_TASKS) {
        return 0;
    }
    return &tasks[id];
}

/**
 * @brief Mark every task slot unused and bind static stacks.
 *
 * Must be called once before task_create(). Does not start any task.
 */
void task_init(void)
{
    uint8_t i;

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        tasks[i].state = TASK_UNUSED;
        tasks[i].id = i;
        tasks[i].stack = user_stacks[i];
        tasks[i].priv = TASK_PRIV_U;
    }
}

/**
 * @brief Create a ready task with an explicit privilege.
 *
 * Used to start the machine-mode shell. Other tasks should use task_create().
 *
 * @param name Debug name stored by pointer; the string must remain valid.
 * @param entry Task body. Called with arg as its only argument.
 * @param arg Opaque value passed to entry.
 * @param priority Scheduling priority. Higher numbers run first.
 * @param priv TASK_PRIV_U or TASK_PRIV_M.
 * @return Task id in [0, CONFIG_MAX_TASKS) on success, or -1 if the table is full.
 */
int task_create_priv(const char *name, void (*entry)(void *), void *arg,
                     uint8_t priority, uint8_t priv)
{
    uint8_t i;

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        if (tasks[i].state == TASK_UNUSED) {
            tasks[i].name = name;
            tasks[i].entry = entry;
            tasks[i].arg = arg;
            tasks[i].priority = priority;
            tasks[i].base_priority = priority;
            tasks[i].wake_tick = 0;
            tasks[i].priv = (priv == TASK_PRIV_M) ? TASK_PRIV_M : TASK_PRIV_U;
            tasks[i].state = TASK_READY;
            trap_frame_init(&tasks[i]);
            return (int)i;
        }
    }
    return -1;
}

/**
 * @brief Create a ready U-mode task in the first free slot.
 *
 * Builds an initial trap frame so the first switch enters entry(arg) in
 * user mode and returns through task_exit() if entry returns.
 *
 * @param name Debug name stored by pointer; the string must remain valid.
 * @param entry Task body. Called with arg as its only argument.
 * @param arg Opaque value passed to entry.
 * @param priority Scheduling priority. Higher numbers run first.
 * @return Task id in [0, CONFIG_MAX_TASKS) on success, or -1 if the table is full.
 */
int task_create(const char *name, void (*entry)(void *), void *arg, uint8_t priority)
{
    return task_create_priv(name, entry, arg, priority, TASK_PRIV_U);
}

/**
 * @brief Kernel-side exit used by the syscall handler.
 */
void task_exit_now(void)
{
    if (task_current() != 0) {
        mutex_abandon_task(task_current());
        task_current()->state = TASK_UNUSED;
        task_current()->wake_tick = 0;
    }
    sched_request();
}

/**
 * @brief Kernel-side yield used by the syscall handler.
 */
void task_yield_now(void)
{
    if (task_current() != 0 && task_current()->state == TASK_RUNNING) {
        task_current()->state = TASK_READY;
    }
    sched_request();
}

/**
 * @brief Mark the current U-mode task unused after a fault.
 *
 * Idle is left alive. The scheduler is asked to pick another task.
 * Defined for the trap handler; not a syscall.
 */
void task_fault_kill(void)
{
    struct tcb *self = task_current();

    if (self == 0) {
        return;
    }
    if (self->name != 0 && self->name[0] == 'i' && self->name[1] == 'd' &&
        self->name[2] == 'l' && self->name[3] == 'e' && self->name[4] == '\0') {
        return;
    }
    mutex_abandon_task(self);
    self->state = TASK_UNUSED;
    self->wake_tick = 0;
    sched_request();
}

/**
 * @brief Return a short name for a task_state value.
 *
 * @param state One of enum task_state.
 * @return Static string such as "ready" or "blocked". Unknown values
 *         return "unknown".
 */
const char *task_state_name(uint8_t state)
{
    switch (state) {
    case TASK_UNUSED:
        return "unused";
    case TASK_READY:
        return "ready";
    case TASK_RUNNING:
        return "running";
    case TASK_BLOCKED:
        return "blocked";
    default:
        return "unknown";
    }
}

/**
 * @brief Return "M" or "U" for a task privilege value.
 *
 * @param priv TASK_PRIV_M or TASK_PRIV_U.
 * @return Static string "M" or "U".
 */
const char *task_priv_name(uint8_t priv)
{
    return (priv == TASK_PRIV_M) ? "M" : "U";
}

/**
 * @brief Compare two NUL-terminated strings.
 *
 * @param a First string. Must not be NULL.
 * @param b Second string. Must not be NULL.
 * @return 1 if the strings are equal, otherwise 0.
 */
static int str_eq(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

/**
 * @brief Find a live task by name.
 *
 * @param name Task name to search for. Must not be NULL.
 * @return Matching TCB, or NULL if no live task has that name.
 */
struct tcb *task_find(const char *name)
{
    uint8_t i;

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        if (tasks[i].state != TASK_UNUSED && tasks[i].name != 0 &&
            str_eq(tasks[i].name, name)) {
            return &tasks[i];
        }
    }
    return 0;
}

/**
 * @brief Stop a task that is not the caller.
 *
 * Idle cannot be killed. If the target is the current task, this behaves
 * like task_exit(). Otherwise the slot is marked unused and a reschedule
 * is requested.
 *
 * @param id Task index returned by task_create().
 * @return 0 on success, or -1 if the id is invalid or names idle.
 */
int task_kill(uint8_t id)
{
    struct tcb *task = task_get(id);

    if (task == 0 || task->state == TASK_UNUSED) {
        return -1;
    }
    if (task->name != 0 && str_eq(task->name, "idle")) {
        return -1;
    }
    if (task == task_current()) {
        task_exit_now();
        return 0;
    }

    mutex_abandon_task(task);
    task->state = TASK_UNUSED;
    task->wake_tick = 0;
    sched_request();
    return 0;
}
