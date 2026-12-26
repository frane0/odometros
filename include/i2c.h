#ifndef ODOMETROS_I2C_H
#define ODOMETROS_I2C_H

#include <stdint.h>

/**
 * @brief Initialize the OpenCores I2C master at 100 kHz.
 *
 * Enables the core with interrupts disabled. Transfers are polled.
 */
void i2c_init(void);

/**
 * @brief Write bytes to a 7-bit slave, then STOP.
 *
 * @param addr7 7-bit slave address.
 * @param data Bytes to send. Must not be NULL when len is non-zero.
 * @param len Number of bytes.
 * @return 0 on ACK from every byte, or -1 on NACK, arbitration loss,
 *         or timeout.
 */
int i2c_write(uint8_t addr7, const uint8_t *data, uint32_t len);

/**
 * @brief Write a prefix, repeated-START, then read bytes from a slave.
 *
 * Typical register read: wr holds the register address, rd receives the
 * payload. The last read byte is followed by NACK and STOP.
 *
 * @param addr7 7-bit slave address.
 * @param wr Prefix bytes. Must not be NULL when wr_len is non-zero.
 * @param wr_len Number of prefix bytes. Zero skips the write phase.
 * @param rd Destination buffer. Must not be NULL when rd_len is non-zero.
 * @param rd_len Number of bytes to read.
 * @return 0 on success, or -1 on NACK, arbitration loss, or timeout.
 */
int i2c_write_read(uint8_t addr7, const uint8_t *wr, uint32_t wr_len,
                   uint8_t *rd, uint32_t rd_len);

#endif
