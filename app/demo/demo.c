#include "config.h"
#include "demo.h"
#include "kconsole.h"
#include "mutex.h"
#include "task.h"

#include <stdint.h>

static struct mutex demo_lock;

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
 * @brief Return 1 if a live task already uses this name.
 *
 * @param name Task name to search for. Must not be NULL.
 * @return 1 if found, otherwise 0.
 */
static int name_in_use(const char *name)
{
    uint8_t i;

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        struct tcb *task = task_get(i);

        if (task != 0 && task->state != TASK_UNUSED && task->name != 0 &&
            str_eq(task->name, name)) {
            return 1;
        }
    }
    return 0;
}

/**
 * @brief Low-priority demo task that prints "L".
 *
 * @param arg Unused.
 */
static void low_task(void *arg)
{
    (void)arg;
    for (;;) {
        mutex_lock(&demo_lock);
        kconsole_puts("L\n");
        mutex_unlock(&demo_lock);
        task_delay(50);
    }
}

/**
 * @brief High-priority demo task that prints "H".
 *
 * @param arg Unused.
 */
static void high_task(void *arg)
{
    (void)arg;
    for (;;) {
        task_delay(120);
        mutex_lock(&demo_lock);
        kconsole_puts("H\n");
        mutex_unlock(&demo_lock);
    }
}

/**
 * @brief Round-robin demo task that prints "A".
 *
 * @param arg Unused.
 */
static void rr_a(void *arg)
{
    (void)arg;
    for (;;) {
        mutex_lock(&demo_lock);
        kconsole_puts("A\n");
        mutex_unlock(&demo_lock);
        task_delay(80);
    }
}

/**
 * @brief Round-robin demo task that prints "B".
 *
 * @param arg Unused.
 */
static void rr_b(void *arg)
{
    (void)arg;
    for (;;) {
        mutex_lock(&demo_lock);
        kconsole_puts("B\n");
        mutex_unlock(&demo_lock);
        task_delay(80);
    }
}

/**
 * @brief Initialize demo program state, including the shared print mutex.
 */
void demo_init(void)
{
    mutex_init(&demo_lock);
}

/**
 * @brief Start a built-in demo task by name.
 *
 * @param name Program name. Must not be NULL.
 * @return Task id on success, -1 if the name is unknown, -2 if a task with
 *         that name is already running, or -3 if the task table is full.
 */
int demo_start(const char *name)
{
    void (*entry)(void *) = 0;
    uint8_t priority = CONFIG_PRIO_NORMAL;
    const char *task_name = 0;

    if (str_eq(name, "high")) {
        entry = high_task;
        priority = CONFIG_PRIO_HIGH;
        task_name = "high";
    } else if (str_eq(name, "low")) {
        entry = low_task;
        priority = CONFIG_PRIO_LOW;
        task_name = "low";
    } else if (str_eq(name, "rr_a")) {
        entry = rr_a;
        priority = CONFIG_PRIO_NORMAL;
        task_name = "rr_a";
    } else if (str_eq(name, "rr_b")) {
        entry = rr_b;
        priority = CONFIG_PRIO_NORMAL;
        task_name = "rr_b";
    } else {
        return -1;
    }

    if (name_in_use(task_name)) {
        return -2;
    }
    return task_create(task_name, entry, 0, priority);
}

/**
 * @brief Drop mutex ownership or wait state held by a task being killed.
 *
 * @param task Task that is about to be marked unused. Must not be NULL.
 */
void demo_forget_task(struct tcb *task)
{
    mutex_abandon(&demo_lock, task);
}

/**
 * @brief Stop every running demo task.
 *
 * @return Number of tasks that were stopped.
 */
int demo_kill_all(void)
{
    uint8_t i;
    int killed = 0;

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        struct tcb *task = task_get(i);

        if (task == 0 || task->state == TASK_UNUSED || task->name == 0) {
            continue;
        }
        if (str_eq(task->name, "high") || str_eq(task->name, "low") ||
            str_eq(task->name, "rr_a") || str_eq(task->name, "rr_b")) {
            demo_forget_task(task);
            if (task_kill(task->id) == 0) {
                killed++;
            }
        }
    }
    return killed;
}
