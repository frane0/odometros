#include "config.h"
#include "sched.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

static struct tcb tasks[CONFIG_MAX_TASKS];
static uint8_t stacks[CONFIG_MAX_TASKS][CONFIG_TASK_STACK_SIZE] __attribute__((aligned(16)));
void trap_frame_init(struct tcb *task);

struct tcb *task_current(void)
{
    return sched_current;
}

void task_set_current(struct tcb *task)
{
    sched_current = task;
}

struct tcb *task_get(uint8_t id)
{
    if (id >= CONFIG_MAX_TASKS) {
        return 0;
    }
    return &tasks[id];
}

void task_init(void)
{
    uint8_t i;

    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        tasks[i].state = TASK_UNUSED;
        tasks[i].id = i;
        tasks[i].stack = stacks[i];
    }
}

int task_create(const char *name, void (*entry)(void *), void *arg, uint8_t priority)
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
            tasks[i].state = TASK_READY;
            trap_frame_init(&tasks[i]);
            return (int)i;
        }
    }
    return -1;
}

void task_exit(void)
{
    if (task_current() != 0) {
        task_current()->state = TASK_UNUSED;
    }
    sched_request();
    __asm__ volatile ("ecall");
    for (;;) {
    }
}

void task_yield(void)
{
    if (task_current() != 0 && task_current()->state == TASK_RUNNING) {
        task_current()->state = TASK_READY;
    }
    sched_request();
    __asm__ volatile ("ecall");
}

void task_delay(uint32_t ticks)
{
    time_delay(ticks);
}
