#include "mutex.h"
#include "sched.h"
#include "syscall.h"
#include "task.h"

static struct mutex mutex_table[1];

/**
 * @brief Return the kernel mutex for an id, or NULL if id is invalid.
 *
 * @param id Kernel mutex id.
 * @return Pointer to the mutex, or NULL.
 */
static struct mutex *mutex_get(uint32_t id)
{
    if (id >= 1u) {
        return 0;
    }
    return &mutex_table[id];
}

/**
 * @brief Initialize the kernel mutex table.
 *
 * Must be called once before any lock or unlock.
 */
void mutex_init_table(void)
{
    mutex_table[MUTEX_DEMO].owner = 0;
    mutex_table[MUTEX_DEMO].waiter = 0;
    mutex_table[MUTEX_DEMO].locked = 0;
}

/**
 * @brief Kernel-side lock used by the syscall handler.
 *
 * If the lock is free, the caller becomes the owner. If it is held, a
 * higher-priority caller boosts the owner, the caller is blocked, and a
 * reschedule is requested. Ownership is granted later by unlock.
 *
 * @param id Kernel mutex id.
 * @return 0 on success, or -1 if id is invalid.
 */
int mutex_lock_now(uint32_t id)
{
    struct mutex *m = mutex_get(id);
    struct tcb *self = task_current();

    if (m == 0) {
        return -1;
    }

    if (!m->locked) {
        m->locked = 1;
        m->owner = self;
        return 0;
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
    return 0;
}

/**
 * @brief Kernel-side unlock used by the syscall handler.
 *
 * Restores the caller's base priority. If a waiter exists, that waiter is
 * made ready and becomes the new owner. Otherwise the lock is released.
 *
 * @param id Kernel mutex id.
 * @return 0 on success, or -1 if id is invalid.
 */
int mutex_unlock_now(uint32_t id)
{
    struct mutex *m = mutex_get(id);
    struct tcb *self = task_current();

    if (m == 0) {
        return -1;
    }

    if (self != 0) {
        self->priority = self->base_priority;
    }
    if (m->waiter != 0) {
        m->waiter->state = TASK_READY;
        m->locked = 1;
        m->owner = m->waiter;
        m->waiter = 0;
        sched_request();
        return 0;
    }

    m->locked = 0;
    m->owner = 0;
    return 0;
}

/**
 * @brief Remove a task from every kernel mutex it owns or waits on.
 *
 * Used when a task is killed so a mutex cannot keep a dangling owner or
 * waiter pointer.
 *
 * @param task Task being removed. Must not be NULL.
 */
void mutex_abandon_task(struct tcb *task)
{
    struct mutex *m = &mutex_table[MUTEX_DEMO];

    if (m->waiter == task) {
        m->waiter = 0;
    }
    if (m->owner == task) {
        task->priority = task->base_priority;
        if (m->waiter != 0) {
            m->waiter->state = TASK_READY;
            m->locked = 1;
            m->owner = m->waiter;
            m->waiter = 0;
            sched_request();
        } else {
            m->locked = 0;
            m->owner = 0;
        }
    }
}
