#ifndef ODOMETROS_ENCTEST_H
#define ODOMETROS_ENCTEST_H

/**
 * @brief Start the encoder bring-up task if it is not already running.
 *
 * @return Task id on success, -2 if already running, or -3 if the task
 *         table is full.
 */
int enctest_start(void);

/**
 * @brief Stop the encoder bring-up task if it is running.
 *
 * @return 1 if a task was stopped, otherwise 0.
 */
int enctest_stop(void);

/**
 * @brief Encoder test task body.
 *
 * Periodically reads both quadrature channels, prints raw counts, deltas,
 * error counters, and the accumulated output-shaft revolutions of ENC0.
 *
 * @param arg Unused.
 */
void enctest_task(void *arg);

#endif
