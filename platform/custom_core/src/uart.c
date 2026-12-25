#include "console.h"
#include "memmap.h"

#include <stdint.h>

/**
 * @brief Return the MMIO address of a console UART register.
 *
 * The console is UART1. Custom-core UART registers are 4 bytes apart.
 * The data byte lives in bits [7:0].
 *
 * @param index Register index in 0..7.
 * @return Physical address of the register.
 */
static uint32_t uart_reg(uint32_t index)
{
    return CUSTOM_CONSOLE_BASE + (index * UART_REG_STRIDE);
}

/**
 * @brief Write one 32-bit UART register.
 *
 * @param index Register index in 0..7.
 * @param value Word to store. Only bits [7:0] are significant.
 */
static void uart_write(uint32_t index, uint32_t value)
{
    *(volatile uint32_t *)uart_reg(index) = value;
}

/**
 * @brief Read one 32-bit UART register.
 *
 * @param index Register index in 0..7.
 * @return Word read from the device.
 */
static uint32_t uart_read(uint32_t index)
{
    return *(volatile uint32_t *)uart_reg(index);
}

/**
 * @brief Initialize the platform console UART.
 *
 * Programs UART1 for 115200 8N1 with FIFOs enabled and interrupts
 * disabled. The shell polls RX and TX. Telemetry will share this port.
 */
void console_init(void)
{
    uart_write(UART_IER_DLM, 0);
    uart_write(UART_LCR, UART_LCR_DLAB);
    uart_write(UART_RBR_THR, UART_BAUD_DIVISOR);
    uart_write(UART_IER_DLM, 0);
    uart_write(UART_LCR, UART_LCR_8N1);
    uart_write(UART_IIR_FCR, 0x07);
    uart_write(UART_MCR, 0x0b);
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
    while ((uart_read(UART_LSR) & UART_LSR_THRE) == 0) {
    }
    uart_write(UART_RBR_THR, (uint8_t)c);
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
    if ((uart_read(UART_LSR) & UART_LSR_DR) == 0) {
        return 0;
    }
    *out = (char)(uart_read(UART_RBR_THR) & 0xffu);
    return 1;
}
