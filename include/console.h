#ifndef ODOMETROS_CONSOLE_H
#define ODOMETROS_CONSOLE_H

#include <stdint.h>

/**
 * @brief Initialize the platform console UART.
 *
 * On QEMU virt this programs UART0. On the custom core this programs
 * UART1, which currently carries both the shell and later telemetry.
 * Output is polled.
 */
void console_init(void);

/**
 * @brief Write one character to the console.
 *
 * Busy-waits until the UART transmit holding register is empty.
 *
 * @param c Character to send. Not translated.
 */
void console_putc(char c);

/**
 * @brief Write a NUL-terminated string to the console.
 *
 * Each '\n' is preceded by '\r' so terminals that expect CRLF advance
 * correctly.
 *
 * @param s String to print. Must not be NULL.
 */
void console_puts(const char *s);

/**
 * @brief Print an unsigned 32-bit value in decimal.
 *
 * @param value Number to print. Zero is printed as "0".
 */
void console_put_u32(uint32_t value);

/**
 * @brief Print an unsigned 32-bit value as 0x followed by 8 hex digits.
 *
 * @param value Number to print.
 */
void console_put_hex(uint32_t value);

/**
 * @brief Read one received character if the UART has data.
 *
 * Non-blocking. Used by the shell poll loop.
 *
 * @param out Destination for the received byte. Must not be NULL.
 * @return 1 if a byte was stored in out, or 0 if the RX FIFO is empty.
 */
int console_try_getc(char *out);

#endif
