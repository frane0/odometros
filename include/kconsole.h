#ifndef ODOMETROS_KCONSOLE_H
#define ODOMETROS_KCONSOLE_H

#include <stdint.h>

/**
 * @brief Initialize the kernel console lock.
 *
 * Must be called after mutex support is available and before any task
 * prints through the kconsole helpers.
 */
void kconsole_init(void);

/**
 * @brief Write a NUL-terminated string while holding the console lock.
 *
 * @param s String to print. Must not be NULL.
 */
void kconsole_puts(const char *s);

/**
 * @brief Print an unsigned 32-bit decimal value under the console lock.
 *
 * @param value Number to print.
 */
void kconsole_put_u32(uint32_t value);

/**
 * @brief Write one character while holding the console lock.
 *
 * @param c Character to send.
 */
void kconsole_putc(char c);

#endif
