#include "console.h"
#include "memmap.h"

#include <stdint.h>

static inline void mmio_write8(uint32_t addr, uint8_t value)
{
    *(volatile uint8_t *)addr = value;
}

static inline uint8_t mmio_read8(uint32_t addr)
{
    return *(volatile uint8_t *)addr;
}

void console_init(void)
{
    uint32_t base = QEMU_UART0_BASE;

    mmio_write8(base + UART_IER, 0);
    mmio_write8(base + UART_LCR, UART_LCR_DLAB);
    mmio_write8(base + UART_RBR_THR, 1);
    mmio_write8(base + UART_IER, 0);
    mmio_write8(base + UART_LCR, UART_LCR_8N1);
    mmio_write8(base + UART_IIR_FCR, 0x07);
    mmio_write8(base + UART_MCR, 0x0b);
}

void console_putc(char c)
{
    uint32_t base = QEMU_UART0_BASE;

    while ((mmio_read8(base + UART_LSR) & UART_LSR_THRE) == 0) {
    }
    mmio_write8(base + UART_RBR_THR, (uint8_t)c);
}

void console_puts(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') {
            console_putc('\r');
        }
        console_putc(*s++);
    }
}
