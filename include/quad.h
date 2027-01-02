#ifndef ODOMETROS_QUAD_H
#define ODOMETROS_QUAD_H

#include <stdint.h>

/**
 * Latest quadrature sample captured by the driver.
 */
struct quad_sample {
    int32_t count[2];  /**< Signed x4 counts for left and right wheels. */
    uint32_t error[2]; /**< Hardware decode error counters. */
};

/**
 * @brief Initialize the quadrature decoder and clear pending IRQs.
 */
void quad_init(void);

/**
 * @brief Enable quadrature interrupts on the platform IRQ controller.
 */
void quad_enable_irq(void);

/**
 * @brief Service a quadrature interrupt.
 *
 * Follows the hardware order: read counts, read irq_status, W1C clear,
 * then read counts again if needed.
 */
void quad_irq(void);

/**
 * @brief Copy the latest wheel counts and error counters.
 *
 * User tasks reach this through a syscall stub. Kernel code should call
 * quad_hw_read().
 *
 * @param out Destination sample. Must not be NULL.
 */
void quad_read(struct quad_sample *out);

/**
 * @brief Copy the latest wheel counts from the platform driver.
 *
 * Machine-mode only. Used by the syscall handler.
 *
 * @param out Destination sample. Must not be NULL.
 */
void quad_hw_read(struct quad_sample *out);

#endif
