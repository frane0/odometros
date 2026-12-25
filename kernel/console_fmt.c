#include "console.h"

#include <stdint.h>

/**
 * @brief Write a NUL-terminated string to the console.
 *
 * Each '\n' is preceded by '\r' so terminals that expect CRLF advance
 * correctly.
 *
 * @param s String to print. Must not be NULL.
 */
void console_puts(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') {
            console_putc('\r');
        }
        console_putc(*s++);
    }
}

/**
 * @brief Print an unsigned 32-bit value in decimal.
 *
 * @param value Number to print. Zero is printed as "0".
 */
void console_put_u32(uint32_t value)
{
    char buf[10];
    int i = 0;

    if (value == 0) {
        console_putc('0');
        return;
    }

    while (value > 0) {
        buf[i++] = (char)('0' + (value % 10u));
        value /= 10u;
    }
    while (i > 0) {
        console_putc(buf[--i]);
    }
}

/**
 * @brief Print an unsigned 32-bit value as 0x followed by 8 hex digits.
 *
 * @param value Number to print.
 */
void console_put_hex(uint32_t value)
{
    static const char hex[] = "0123456789abcdef";
    int shift;

    console_puts("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        console_putc(hex[(value >> shift) & 0xfu]);
    }
}
