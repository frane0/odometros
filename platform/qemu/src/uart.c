#include "console.h"
#include "memmap.h"

#include <stdint.h>

/**
 * @brief Write one byte to a memory-mapped device register.
 *
 * @param addr Physical MMIO address.
 * @param value Byte to store.
 */
static inline void mmio_write8(uint32_t addr, uint8_t value)
{
    *(volatile uint8_t *)addr = value;
}

/**
 * @brief Read one byte from a memory-mapped device register.
 *
 * @param addr Physical MMIO address.
 * @return Byte read from the device.
 */
static inline uint8_t mmio_read8(uint32_t addr)
{
    return *(volatile uint8_t *)addr;
}

/**
 * @brief Initialize the platform console UART.
 *
 * Programs QEMU virt UART0 for 8N1 with FIFOs enabled and interrupts
 * disabled. Baud divisor is 1, which is sufficient for the virt model.
 * Output is polled.
 */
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

/**
 * @brief Write one character to the console.
 *
 * Busy-waits until the UART transmit holding register is empty.
 *
 * @param c Character to send. Not translated.
 */
void console_putc(char c)
{
    uint32_t base = QEMU_UART0_BASE;

    while ((mmio_read8(base + UART_LSR) & UART_LSR_THRE) == 0) {
    }
    mmio_write8(base + UART_RBR_THR, (uint8_t)c);
}

/**
 * @brief Read one received character if the UART has data.
 *
 * Non-blocking. Checks LSR data-ready and, if set, reads RBR.
 *
 * @param out Destination for the received byte. Must not be NULL.
 * @return 1 if a byte was stored in out, or 0 if the RX FIFO is empty.
 */
int console_try_getc(char *out)
{
    uint32_t base = QEMU_UART0_BASE;

    if ((mmio_read8(base + UART_LSR) & UART_LSR_DR) == 0) {
        return 0;
    }
    *out = (char)mmio_read8(base + UART_RBR_THR);
    return 1;
}
