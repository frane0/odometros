#include "imu.h"
#include "memmap.h"

#include <stdint.h>

/**
 * @brief Return the MMIO address of a UART0 register.
 *
 * @param index Register index in 0..7.
 * @return Physical address.
 */
static uint32_t uart_reg(uint32_t index)
{
    return CUSTOM_UART0_BASE + (index * UART_REG_STRIDE);
}

/**
 * @brief Write one UART0 register.
 *
 * @param index Register index.
 * @param value Word to store.
 */
static void uart_write(uint32_t index, uint32_t value)
{
    *(volatile uint32_t *)uart_reg(index) = value;
}

/**
 * @brief Read one UART0 register.
 *
 * @param index Register index.
 * @return Register value.
 */
static uint32_t uart_read(uint32_t index)
{
    return *(volatile uint32_t *)uart_reg(index);
}

/**
 * @brief Platform UART0/IMU bus initialization.
 *
 * Programs UART0 for 115200 8N1 with FIFOs enabled and interrupts disabled.
 */
void imu_bus_init(void)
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
 * @brief Write bytes to the IMU UART.
 *
 * @param data Bytes to send. Must not be NULL.
 * @param len Number of bytes.
 */
void imu_bus_write(const uint8_t *data, uint32_t len)
{
    uint32_t i;

    for (i = 0; i < len; i++) {
        while ((uart_read(UART_LSR) & UART_LSR_THRE) == 0) {
        }
        uart_write(UART_RBR_THR, data[i]);
    }
}

/**
 * @brief Read one IMU UART byte with a short poll timeout.
 *
 * @param out Destination byte. Must not be NULL.
 * @return 1 if a byte was read, or 0 on timeout.
 */
int imu_bus_read_byte(uint8_t *out)
{
    uint32_t spin;

    for (spin = 0; spin < 200000u; spin++) {
        if ((uart_read(UART_LSR) & UART_LSR_DR) != 0) {
            *out = (uint8_t)(uart_read(UART_RBR_THR) & 0xffu);
            return 1;
        }
    }
    return 0;
}

/**
 * @brief Drop any unread bytes waiting in the IMU UART RX FIFO.
 *
 * Reads RBR until data-ready clears, with a small upper bound so a stuck
 * UART cannot hang the caller.
 */
void imu_bus_flush(void)
{
    uint32_t guard;

    for (guard = 0; guard < 32u; guard++) {
        if ((uart_read(UART_LSR) & UART_LSR_DR) == 0) {
            return;
        }
        (void)uart_read(UART_RBR_THR);
    }
}
