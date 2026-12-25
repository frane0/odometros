#ifndef ODOMETROS_DEMO_H
#define ODOMETROS_DEMO_H

#include "task.h"

/**
 * @brief Initialize demo program state, including the shared print mutex.
 */
void demo_init(void);

/**
 * @brief Start a built-in demo task by name.
 *
 * Known names are high, low, rr_a, and rr_b. The matching shell commands
 * use the same names.
 *
 * @param name Program name. Must not be NULL.
 * @return Task id on success, -1 if the name is unknown, -2 if a task with
 *         that name is already running, or -3 if the task table is full.
 */
int demo_start(const char *name);

/**
 * @brief Stop every running demo task.
 *
 * Idle and shell are left alone. Used by the shell Ctrl+C handler.
 *
 * @return Number of tasks that were stopped.
 */
int demo_kill_all(void);

/**
 * @brief Drop mutex ownership or wait state held by a task being killed.
 *
 * @param task Task that is about to be marked unused. Must not be NULL.
 */
void demo_forget_task(struct tcb *task);

#endif
