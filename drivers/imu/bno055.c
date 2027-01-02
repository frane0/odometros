#include "gpio.h"
#include "imu.h"
#include "timer.h"

#include <stdint.h>

#define BNO_START_WRITE 0xaau
#define BNO_START_READ  0xaau
#define BNO_WRITE       0x00u
#define BNO_READ        0x01u
#define BNO_ACK_ERR     0xeeu
#define BNO_ACK_OK      0xbbu
#define BNO_WRITE_OK    0x01u
#define BNO_REG_CHIP_ID 0x00u
#define BNO_REG_ACC     0x08u
#define BNO_REG_GYR_Z   0x16u
#define BNO_REG_EUL     0x1au
#define BNO_REG_OPR     0x3du
#define BNO_MODE_CONFIG 0x00u
#define BNO_MODE_NDOF   0x0cu
#define BNO_CHIP_ID     0xa0u
#define BNO_CHUNK       2u
#define BNO_CHUNK_GAP   2u
#define BNO_RETRY_MAX   3
#define BNO_RECOVER_TICKS 40u

/**
 * @brief Send a BNO055 UART frame in 2-byte chunks.
 *
 * The sensor RX path overflows easily if a full command is pushed at
 * wire speed. A short gap between chunks stays well below the 30 ms
 * inter-byte timeout.
 *
 * @param data Frame bytes. Must not be NULL.
 * @param len Number of bytes.
 */
static void bno_send(const uint8_t *data, uint8_t len)
{
    uint8_t i = 0;

    while (i < len) {
        uint8_t chunk = (uint8_t)(len - i);

        if (chunk > BNO_CHUNK) {
            chunk = BNO_CHUNK;
        }
        imu_bus_write(data + i, chunk);
        i = (uint8_t)(i + chunk);
        if (i < len) {
            timer_spin_ticks(BNO_CHUNK_GAP);
        }
    }
}

/**
 * @brief Resynchronize the BNO055 UART after a failed transaction.
 *
 * Drains leftover host RX bytes and waits longer than the sensor
 * character timeout so the next command starts on a clean frame.
 */
static void bno_recover(void)
{
    imu_bus_flush();
    timer_spin_ticks(BNO_RECOVER_TICKS);
}

/**
 * @brief Write one BNO055 register over UART.
 *
 * @param reg Register address.
 * @param value Byte to write.
 * @return 0 on ACK, or -1 on timeout or error reply.
 */
static int bno_write_once(uint8_t reg, uint8_t value)
{
    uint8_t cmd[5];
    uint8_t ack0;
    uint8_t ack1;

    cmd[0] = BNO_START_WRITE;
    cmd[1] = BNO_WRITE;
    cmd[2] = reg;
    cmd[3] = 1;
    cmd[4] = value;
    imu_bus_flush();
    bno_send(cmd, 5);
    if (!imu_bus_read_byte(&ack0) || !imu_bus_read_byte(&ack1)) {
        return -1;
    }
    if (ack0 != BNO_ACK_ERR || ack1 != BNO_WRITE_OK) {
        return -1;
    }
    return 0;
}

/**
 * @brief Write one BNO055 register, retrying after UART errors.
 *
 * @param reg Register address.
 * @param value Byte to write.
 * @return 0 on ACK, or -1 if every attempt failed.
 */
static int bno_write(uint8_t reg, uint8_t value)
{
    int attempt;

    for (attempt = 0; attempt < BNO_RETRY_MAX; attempt++) {
        if (bno_write_once(reg, value) == 0) {
            return 0;
        }
        imu_bus_flush();
        timer_spin_ticks(BNO_CHUNK_GAP);
    }
    bno_recover();
    return -1;
}

/**
 * @brief Read bytes from a BNO055 register over UART.
 *
 * A failed read replies with 0xEE plus a status byte. Both bytes are
 * consumed so the next command is not parsed out of sync.
 *
 * @param reg Starting register address.
 * @param out Destination buffer. Must not be NULL.
 * @param len Number of bytes to read.
 * @return 0 on success, or -1 on timeout or error reply.
 */
static int bno_read_once(uint8_t reg, uint8_t *out, uint8_t len)
{
    uint8_t cmd[4];
    uint8_t hdr;
    uint8_t got;
    uint8_t status;
    uint8_t i;

    cmd[0] = BNO_START_READ;
    cmd[1] = BNO_READ;
    cmd[2] = reg;
    cmd[3] = len;
    imu_bus_flush();
    bno_send(cmd, 4);
    if (!imu_bus_read_byte(&hdr)) {
        return -1;
    }
    if (hdr == BNO_ACK_ERR) {
        (void)imu_bus_read_byte(&status);
        return -1;
    }
    if (hdr != BNO_ACK_OK) {
        return -1;
    }
    if (!imu_bus_read_byte(&got) || got != len) {
        return -1;
    }
    for (i = 0; i < len; i++) {
        if (!imu_bus_read_byte(&out[i])) {
            return -1;
        }
    }
    return 0;
}

/**
 * @brief Read BNO055 registers, retrying after UART errors.
 *
 * @param reg Starting register address.
 * @param out Destination buffer. Must not be NULL.
 * @param len Number of bytes to read.
 * @return 0 on success, or -1 if every attempt failed.
 */
static int bno_read(uint8_t reg, uint8_t *out, uint8_t len)
{
    int attempt;

    for (attempt = 0; attempt < BNO_RETRY_MAX; attempt++) {
        if (bno_read_once(reg, out, len) == 0) {
            return 0;
        }
        imu_bus_flush();
        timer_spin_ticks(BNO_CHUNK_GAP);
    }
    bno_recover();
    return -1;
}

/**
 * @brief Reset and configure the IMU.
 *
 * Holds the BNO055 in reset, releases it, checks CHIP_ID, and switches to
 * NDOF mode.
 *
 * @return 0 on success, or -1 if the sensor did not respond.
 */
int imu_init(void)
{
    uint8_t id = 0;

    imu_bus_init();
    gpio_imu_reset(1);
    timer_spin_ticks(20);
    gpio_imu_reset(0);
    timer_spin_ticks(700);
    imu_bus_flush();
    if (bno_read(BNO_REG_CHIP_ID, &id, 1) != 0 || id != BNO_CHIP_ID) {
        return -1;
    }
    if (bno_write(BNO_REG_OPR, BNO_MODE_CONFIG) != 0) {
        return -1;
    }
    timer_spin_ticks(20);
    if (bno_write(BNO_REG_OPR, BNO_MODE_NDOF) != 0) {
        return -1;
    }
    timer_spin_ticks(20);
    return 0;
}

/**
 * @brief Read gyro Z and accelerometer axes.
 *
 * @param out Destination sample. Must not be NULL.
 * @return 0 on success, or -1 on timeout or protocol error.
 */
int imu_hw_read(struct imu_sample *out)
{
    uint8_t acc[6];
    uint8_t gyr[2];

    out->ok = 0;
    if (bno_read(BNO_REG_ACC, acc, 6) != 0) {
        return -1;
    }
    if (bno_read(BNO_REG_GYR_Z, gyr, 2) != 0) {
        return -1;
    }
    out->accel[0] = (int16_t)((uint16_t)acc[1] << 8 | acc[0]);
    out->accel[1] = (int16_t)((uint16_t)acc[3] << 8 | acc[2]);
    out->accel[2] = (int16_t)((uint16_t)acc[5] << 8 | acc[4]);
    out->gyro_z = (int16_t)((uint16_t)gyr[1] << 8 | gyr[0]);
    out->ok = 1;
    return 0;
}

/**
 * @brief Read fused yaw, pitch, and roll.
 *
 * Burst-reads EUL_Heading, EUL_Roll, and EUL_Pitch. Default BNO055 units
 * are 16 LSB per degree.
 *
 * @param out Destination sample. Must not be NULL.
 * @return 0 on success, or -1 on timeout or protocol error.
 */
int imu_hw_read_euler(struct imu_euler *out)
{
    uint8_t eul[6];

    out->ok = 0;
    if (bno_read(BNO_REG_EUL, eul, 6) != 0) {
        return -1;
    }
    out->yaw = (int16_t)((uint16_t)eul[1] << 8 | eul[0]);
    out->roll = (int16_t)((uint16_t)eul[3] << 8 | eul[2]);
    out->pitch = (int16_t)((uint16_t)eul[5] << 8 | eul[4]);
    out->ok = 1;
    return 0;
}
