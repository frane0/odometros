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
 * @brief Return the compare deadline currently armed for the next tick.
 *
 * Valid until timer_irq() advances the deadline. Used by the interrupt
 * latency bench to subtract the match instant from the trap-entry sample.
 *
 * @return Absolute mtime/mtimecmp deadline in timer cycles.
 */
uint64_t timer_deadline(void);

/**
 * @brief Return the programmed tick interval in timer cycles.
 *
 * @return Cycles between periodic timer interrupts, or 0 before start.
 */
uint32_t timer_interval_cycles(void);

#endif
