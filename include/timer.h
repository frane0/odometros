#ifndef ODOMETROS_TIMER_H
#define ODOMETROS_TIMER_H

#include <stdint.h>

/**
 * @brief Reset the software tick counter and disarm the platform timer.
 *
 * Sets ticks and the programmed interval to zero and writes a far-future
 * compare value so no timer interrupt is pending.
 */
void timer_init(void);

/**
 * @brief Start the kernel tick at CONFIG_TICK_HZ.
 *
 * Converts the configured tick rate into platform cycles and calls
 * timer_start_periodic().
 */
void timer_start_tick(void);

/**
 * @brief Arm a periodic machine timer interrupt.
 *
 * Programs the first deadline at now + interval_cycles, stores the interval
 * for later IRQs, and enables the machine timer interrupt in mie.
 *
 * @param interval_cycles Number of platform timer cycles between ticks.
 */
void timer_start_periodic(uint32_t interval_cycles);

/**
 * @brief Handle one machine timer interrupt.
 *
 * Increments the software tick count and advances the compare deadline by
 * the programmed interval so the next interrupt stays periodic.
 */
void timer_irq(void);

/**
 * @brief Return the number of timer ticks since timer_init().
 *
 * @return Software tick count. Wraps at 2^32.
 */
uint32_t timer_ticks(void);

/**
 * @brief Busy-wait for a number of kernel ticks using the hardware timer.
 *
 * Safe inside a trap handler because it polls mtime instead of sleeping
 * the current task. Used by the IMU driver while a syscall is in progress.
 *
 * @param ticks Number of kernel ticks to wait.
 */
void timer_spin_ticks(uint32_t ticks);

#endif
