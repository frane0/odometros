#ifndef ODOMETROS_PMP_H
#define ODOMETROS_PMP_H

#include "task.h"

#include <stdint.h>

/**
 * @brief Record the user RX window exported by the linker.
 *
 * Must run in machine mode before the first U-mode task is entered.
 * Also enables the cycle, time, and instret counters for U-mode.
 */
void pmp_init(void);

/**
 * @brief Program the four PMP entries for one task and return to it.
 *
 * U-mode tasks receive execute access to the shared user text/rodata
 * window and read/write access to their own 1 KiB stack. Machine-mode
 * tasks are left unrestricted because unlocked PMP entries do not bind M.
 * Entries are never locked so they can be rewritten on every switch.
 *
 * @param task Task that is about to run. Must not be NULL.
 */
void pmp_apply(const struct tcb *task);

/**
 * @brief Program PMP for the task that the scheduler has selected.
 *
 * Uses sched_current. Safe to call from the trap return path.
 */
void pmp_apply_current(void);

/**
 * @brief Return non-zero if [addr, addr+len) is readable by the task.
 *
 * Machine-mode tasks may read any address. U-mode tasks may read their
 * own stack or the shared user RX window.
 *
 * @param task Calling task. Must not be NULL.
 * @param addr Start of the range.
 * @param len Byte count. Zero is treated as valid.
 * @return 1 if the range is allowed, otherwise 0.
 */
int pmp_user_readable(const struct tcb *task, uint32_t addr, uint32_t len);

/**
 * @brief Return non-zero if [addr, addr+len) is writable by the task.
 *
 * Machine-mode tasks may write any address. U-mode tasks may write only
 * their own stack.
 *
 * @param task Calling task. Must not be NULL.
 * @param addr Start of the range.
 * @param len Byte count. Zero is treated as valid.
 * @return 1 if the range is allowed, otherwise 0.
 */
int pmp_user_writable(const struct tcb *task, uint32_t addr, uint32_t len);

#endif
