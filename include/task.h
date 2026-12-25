#ifndef ODOMETROS_TASK_H
#define ODOMETROS_TASK_H

#include <stdint.h>

enum task_state {
    TASK_UNUSED = 0,
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED
};

struct tcb {
    uint32_t *sp;
    uint8_t *stack;
    void (*entry)(void *);
    void *arg;
    const char *name;
    uint32_t wake_tick;
    uint8_t id;
    uint8_t priority;
    uint8_t base_priority;
    uint8_t state;
};

void task_init(void);
int task_create(const char *name, void (*entry)(void *), void *arg, uint8_t priority);
struct tcb *task_current(void);
struct tcb *task_get(uint8_t id);
void task_exit(void);
void task_yield(void);
void task_delay(uint32_t ticks);

#endif
