#ifndef ODOMETROS_TIME_H
#define ODOMETROS_TIME_H

#include <stdint.h>

/**
 * @brief Return the kernel tick count.
 *
 * Issues SYS_TICKS from task context.
 *
 * @return Current value of timer_ticks().
 */
uint32_t time_ticks(void);

/**
 * @brief Block the current task for a number of ticks.
 *
 * A delay of 0 yields instead of blocking. Otherwise the kernel marks the
 * caller TASK_BLOCKED until the wake tick is reached.
 *
 * @param ticks Number of kernel ticks to wait. 0 means yield.
 */
void time_delay(uint32_t ticks);

/**
 * @brief Kernel-side tick read used by the syscall handler.
 *
 * @return Current software tick count.
 */
uint32_t time_ticks_now(void);

/**
 * @brief Kernel-side delay used by the syscall handler.
 *
 * @param ticks Number of kernel ticks to wait. 0 yields.
 */
void time_delay_now(uint32_t ticks);

#endif
