#ifndef ODOMETROS_MUTEX_H
#define ODOMETROS_MUTEX_H

#include "task.h"

/**
 * Mutual-exclusion lock with a single waiter and simple priority inheritance.
 *
 * Only one blocked waiter is recorded. A second waiter overwrites waiter.
 */
struct mutex {
    struct tcb *owner;  /**< Task that currently holds the lock, or NULL. */
    struct tcb *waiter; /**< Task blocked on the lock, or NULL. */
    uint8_t locked;     /**< Non-zero while the mutex is held. */
};

/**
 * @brief Initialize a mutex to the unlocked state.
 *
 * @param m Mutex object to initialize. Must not be NULL.
 */
void mutex_init(struct mutex *m);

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
void mutex_lock(struct mutex *m);

/**
 * @brief Release a mutex held by the current task.
 *
 * Restores the caller's base priority, clears ownership, and if a waiter
 * exists marks that waiter TASK_READY and requests a reschedule. The waiter
 * takes the lock after it resumes inside mutex_lock().
 *
 * @param m Mutex to unlock. Must currently be held by the caller.
 */
void mutex_unlock(struct mutex *m);

/**
 * @brief Remove a task from a mutex if it owns or waits on the lock.
 *
 * Used when a task is killed so the mutex cannot keep a dangling owner or
 * waiter pointer.
 *
 * @param m Mutex to repair. Must not be NULL.
 * @param task Task being removed. Must not be NULL.
 */
void mutex_abandon(struct mutex *m, struct tcb *task);

#endif
