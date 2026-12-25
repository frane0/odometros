#include "mutex.h"
#include "sched.h"
#include "task.h"

/**
 * @brief Initialize a mutex to the unlocked state.
 *
 * @param m Mutex object to initialize. Must not be NULL.
 */
void mutex_init(struct mutex *m)
{
    m->owner = 0;
    m->waiter = 0;
    m->locked = 0;
}

/**
 * @brief Acquire a mutex, blocking the current task if it is already held.
 *
 * If the lock is free, the caller becomes the owner and returns immediately.
 * If it is held, a higher-priority caller boosts the owner's current
 * priority, the caller is marked TASK_BLOCKED, and the function traps until
 * the lock is released. After wakeup the caller takes ownership.
 *
 * @param m Mutex to lock. Must have been initialized with mutex_init().
 */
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

/**
 * @brief Release a mutex held by the current task.
 *
 * Restores the caller's base priority, clears ownership, and if a waiter
 * exists marks that waiter TASK_READY and requests a reschedule. The waiter
 * takes the lock after it resumes inside mutex_lock().
 *
 * @param m Mutex to unlock. Must currently be held by the caller.
 */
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

/**
 * @brief Remove a task from a mutex if it owns or waits on the lock.
 *
 * If the task owns the mutex, the lock is released and a waiter is woken.
 * If the task is only waiting, the waiter slot is cleared.
 *
 * @param m Mutex to repair. Must not be NULL.
 * @param task Task being removed. Must not be NULL.
 */
void mutex_abandon(struct mutex *m, struct tcb *task)
{
    if (m->waiter == task) {
        m->waiter = 0;
    }
    if (m->owner == task) {
        task->priority = task->base_priority;
        m->locked = 0;
        m->owner = 0;
        if (m->waiter != 0) {
            m->waiter->state = TASK_READY;
            sched_request();
        }
    }
}
