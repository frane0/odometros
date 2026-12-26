#include "i2c.h"
#include "memmap.h"

#include <stdint.h>

/** Poll iterations before a transfer is treated as timed out. */
#define I2C_TIMEOUT_SPINS 200000u

/**
 * @brief Read one I2C register.
 *
 * @param addr Physical register address.
 * @return Register value. Data is in bits [7:0].
 */
static uint32_t i2c_read(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

/**
 * @brief Write one I2C register.
 *
 * @param addr Physical register address.
 * @param value Word to store. Only bits [7:0] are significant.
 */
static void i2c_write_reg(uint32_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

/**
 * @brief Acknowledge a completed I2C command.
 */
static void i2c_iack(void)
{
    i2c_write_reg(I2C_CR_SR, I2C_CR_IACK);
}

/**
 * @brief Wait until the core finishes a command.
 *
 * Completion is IF. RD/WR also raise TIP until the byte finishes.
 * Clock stretching keeps TIP set until the slave releases SCL.
 *
 * @param wait_tip Non-zero if the command sets TIP.
 * @return Status register on completion, or 0xffffffff on timeout.
 */
static uint32_t i2c_wait(int wait_tip)
{
    uint32_t spin;
    uint32_t sr;

    for (spin = 0; spin < I2C_TIMEOUT_SPINS; spin++) {
        sr = i2c_read(I2C_CR_SR);
        if ((sr & I2C_SR_AL) != 0) {
            return sr;
        }
        if ((sr & I2C_SR_IF) != 0) {
            if (!wait_tip || (sr & I2C_SR_TIP) == 0) {
                return sr;
            }
        }
    }
    return 0xffffffffu;
}

/**
 * @brief Issue STOP and wait for the bus to go idle.
 *
 * Used after a failed transfer so the next START is legal.
 */
static void i2c_stop(void)
{
    i2c_write_reg(I2C_CR_SR, I2C_CR_STO);
    (void)i2c_wait(0);
    i2c_iack();
}

/**
 * @brief Wait until the I2C bus is not busy.
 *
 * @return 0 when BUSY clears, or -1 on timeout.
 */
static int i2c_wait_idle(void)
{
    uint32_t spin;

    for (spin = 0; spin < I2C_TIMEOUT_SPINS; spin++) {
        if ((i2c_read(I2C_CR_SR) & I2C_SR_BUSY) == 0) {
            return 0;
        }
    }
    return -1;
}

/**
 * @brief Run one START/WRITE/READ command and check ACK when required.
 *
 * @param value Byte to place in TXR for a write. Ignored on read.
 * @param cmd CR bits other than IACK.
 * @param check_ack Non-zero to require slave ACK after a write.
 * @param read_out Destination for RXR after a read. May be NULL.
 * @return 0 on success, or -1 on NACK, arbitration loss, or timeout.
 */
static int i2c_cmd(uint8_t value, uint32_t cmd, int check_ack, uint8_t *read_out)
{
    uint32_t sr;
    int wait_tip = ((cmd & (I2C_CR_RD | I2C_CR_WR)) != 0);

    if ((cmd & I2C_CR_WR) != 0) {
        i2c_write_reg(I2C_TXR_RXR, value);
    }
    i2c_write_reg(I2C_CR_SR, cmd);
    sr = i2c_wait(wait_tip);
    if (sr == 0xffffffffu || (sr & I2C_SR_AL) != 0) {
        i2c_iack();
        i2c_stop();
        return -1;
    }
    if (check_ack && (sr & I2C_SR_RXACK) != 0) {
        i2c_iack();
        i2c_stop();
        return -1;
    }
    if (read_out != 0) {
        *read_out = (uint8_t)(i2c_read(I2C_TXR_RXR) & 0xffu);
    }
    i2c_iack();
    return 0;
}

/**
 * @brief Initialize the OpenCores I2C master at 100 kHz.
 *
 * Prescale may be written only while the core is disabled. Interrupts
 * stay off; callers poll TIP and IF.
 */
void i2c_init(void)
{
    i2c_write_reg(I2C_CTR, 0);
    i2c_write_reg(I2C_PRER_LO, I2C_PRESCALE_100KHZ);
    i2c_write_reg(I2C_PRER_HI, 0);
    i2c_write_reg(I2C_CTR, I2C_CTR_EN);
    i2c_iack();
}

/**
 * @brief Write bytes to a 7-bit slave, then STOP.
 *
 * @param addr7 7-bit slave address.
 * @param data Bytes to send. Must not be NULL when len is non-zero.
 * @param len Number of bytes.
 * @return 0 on ACK from every byte, or -1 on NACK, arbitration loss,
 *         or timeout.
 */
int i2c_write(uint8_t addr7, const uint8_t *data, uint32_t len)
{
    uint32_t i;
    uint32_t cmd;

    if (len == 0) {
        return 0;
    }
    if (i2c_wait_idle() != 0) {
        return -1;
    }

    cmd = I2C_CR_STA | I2C_CR_WR;
    if (i2c_cmd((uint8_t)((addr7 << 1) | 0u), cmd, 1, 0) != 0) {
        return -1;
    }
    for (i = 0; i < len; i++) {
        cmd = I2C_CR_WR;
        if (i + 1u == len) {
            cmd |= I2C_CR_STO;
        }
        if (i2c_cmd(data[i], cmd, 1, 0) != 0) {
            return -1;
        }
    }
    return 0;
}

/**
 * @brief Write a prefix, repeated-START, then read bytes from a slave.
 *
 * @param addr7 7-bit slave address.
 * @param wr Prefix bytes. Must not be NULL when wr_len is non-zero.
 * @param wr_len Number of prefix bytes. Zero skips the write phase.
 * @param rd Destination buffer. Must not be NULL when rd_len is non-zero.
 * @param rd_len Number of bytes to read.
 * @return 0 on success, or -1 on NACK, arbitration loss, or timeout.
 */
int i2c_write_read(uint8_t addr7, const uint8_t *wr, uint32_t wr_len,
                   uint8_t *rd, uint32_t rd_len)
{
    uint32_t i;
    uint32_t cmd;

    if (rd_len == 0) {
        return i2c_write(addr7, wr, wr_len);
    }
    if (i2c_wait_idle() != 0) {
        return -1;
    }

    if (wr_len != 0) {
        cmd = I2C_CR_STA | I2C_CR_WR;
        if (i2c_cmd((uint8_t)((addr7 << 1) | 0u), cmd, 1, 0) != 0) {
            return -1;
        }
        for (i = 0; i < wr_len; i++) {
            if (i2c_cmd(wr[i], I2C_CR_WR, 1, 0) != 0) {
                return -1;
            }
        }
    }

    cmd = I2C_CR_STA | I2C_CR_WR;
    if (i2c_cmd((uint8_t)((addr7 << 1) | 1u), cmd, 1, 0) != 0) {
        return -1;
    }

    for (i = 0; i < rd_len; i++) {
        cmd = I2C_CR_RD;
        if (i + 1u == rd_len) {
            cmd |= I2C_CR_ACK | I2C_CR_STO;
        }
        if (i2c_cmd(0, cmd, 0, &rd[i]) != 0) {
            return -1;
        }
    }
    return 0;
}
