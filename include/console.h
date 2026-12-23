#ifndef ODOMETROS_CONSOLE_H
#define ODOMETROS_CONSOLE_H

#include <stdint.h>

void console_init(void);
void console_putc(char c);
void console_puts(const char *s);
void console_put_u32(uint32_t value);
void console_put_hex(uint32_t value);

#endif
