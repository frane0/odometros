#include "mutex.h"
#include "sched.h"
#include "task.h"

void mutex_init(struct mutex *m)
{
    m->owner = 0;
    m->waiter = 0;
    m->locked = 0;
}

void mutex_lock(struct mutex *m)
{
    struct tcb *self = task_current();

    if (!m->locked) {
        m->locked = 1;
        m->owner = self;
        return;
    }

    if (self != 0 && m->owner != 0 && self->priority > m->owner->priority) {
        m->owner->priority = self->priority;
    }

    m->waiter = self;
    if (self != 0) {
        self->state = TASK_BLOCKED;
        self->wake_tick = 0;
    }
    sched_request();
    __asm__ volatile ("ecall");

    m->locked = 1;
    m->owner = self;
    m->waiter = 0;
}

void mutex_unlock(struct mutex *m)
{
    struct tcb *self = task_current();

    if (self != 0) {
        self->priority = self->base_priority;
    }
    m->locked = 0;
    m->owner = 0;
    if (m->waiter != 0) {
        m->waiter->state = TASK_READY;
        sched_request();
    }
}
