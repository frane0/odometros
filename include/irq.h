#ifndef ODOMETROS_IRQ_H
#define ODOMETROS_IRQ_H

/**
 * @brief Initialize the platform external-interrupt controller.
 *
 * On the custom core this leaves all sources disabled until a driver asks
 * for them. On QEMU this is a stub.
 */
void irq_init(void);

/**
 * @brief Enable machine external interrupts in mie.
 */
void irq_enable_cpu(void);

/**
 * @brief Handle one machine external interrupt.
 *
 * Reads the platform pending register and dispatches encoder or UART
 * sources. The handler must be short.
 */
void irq_dispatch(void);

/**
 * @brief Enable or disable one custom-core IRQ source bit.
 *
 * @param bit Source bit in the IRQ enable register.
 * @param enable Non-zero to enable the source.
 */
void irq_set_source(unsigned bit, int enable);

#endif
