#ifndef ODOMETROS_BENCH_H
#define ODOMETROS_BENCH_H

#include <stdint.h>

/**
 * @brief Reset bench state.
 *
 * Must run once before the shell accepts bench commands.
 */
void bench_init(void);

/**
 * @brief Record one timer-interrupt latency sample if the IRQ bench is armed.
 *
 * Called from the trap handler before timer_irq() advances the deadline.
 * Stores (entry_time - deadline) in timer cycles. Drops the sample if the
 * buffer is full.
 *
 * @param entry_time Low half of the time CSR sampled in trap_entry.
 * @param deadline Absolute compare value that raised the interrupt.
 */
void bench_on_timer(uint32_t entry_time, uint64_t deadline);

/**
 * @brief Run one named measurement and print a $BENCH summary line.
 *
 * Accepted names are irq, switch, jitter, and all. The calling shell task
 * blocks until the measurement tasks finish.
 *
 * @param name Bench name. Must not be NULL.
 * @return 0 on success, or -1 if the name is unknown or a run is already
 *         active.
 */
int bench_run(const char *name);

/**
 * @brief Stop bench tasks and disarm interrupt sampling.
 *
 * Used by the shell Ctrl+C handler. Idle and shell are left alone.
 *
 * @return Number of bench tasks that were stopped.
 */
int bench_stop(void);

/**
 * @brief Return 1 while a bench measurement is in progress.
 *
 * @return 1 if busy, otherwise 0.
 */
int bench_busy(void);

#endif
