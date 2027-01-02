#ifndef ODOMETROS_MUTEX_H
#define ODOMETROS_MUTEX_H

#include "task.h"

#include <stdint.h>

/**
 * Mutual-exclusion lock with a single waiter and simple priority inheritance.
 *
 * Only one blocked waiter is recorded. A second waiter overwrites waiter.
 * User tasks refer to a lock by kernel id, not by pointer.
 */
struct mutex {
    struct tcb *owner;  /**< Task that currently holds the lock, or NULL. */
    struct tcb *waiter; /**< Task blocked on the lock, or NULL. */
    uint8_t locked;     /**< Non-zero while the mutex is held. */
};

/**
 * @brief Initialize the kernel mutex table.
 *
 * Must be called once before any lock or unlock.
 */
void mutex_init_table(void);

/**
 * @brief Acquire a kernel mutex, blocking the current task if it is held.
 *
 * Issues SYS_MUTEX_LOCK. The kernel applies priority inheritance and
 * blocks the caller until the lock is released.
 *
 * @param id Kernel mutex id such as MUTEX_DEMO.
 */
void mutex_lock(uint32_t id);

/**
 * @brief Release a kernel mutex held by the current task.
 *
 * Issues SYS_MUTEX_UNLOCK.
 *
 * @param id Kernel mutex id such as MUTEX_DEMO.
 */
void mutex_unlock(uint32_t id);

/**
 * @brief Kernel-side lock used by the syscall handler.
 *
 * @param id Kernel mutex id.
 * @return 0 on success, or -1 if id is invalid.
 */
int mutex_lock_now(uint32_t id);

/**
 * @brief Kernel-side unlock used by the syscall handler.
 *
 * @param id Kernel mutex id.
 * @return 0 on success, or -1 if id is invalid.
 */
int mutex_unlock_now(uint32_t id);

/**
 * @brief Remove a task from every kernel mutex it owns or waits on.
 *
 * Used when a task is killed so a mutex cannot keep a dangling owner or
 * waiter pointer.
 *
 * @param task Task being removed. Must not be NULL.
 */
void mutex_abandon_task(struct tcb *task);

#endif
