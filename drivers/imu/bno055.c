#include "gpio.h"
#include "imu.h"
#include "task.h"

#include <stdint.h>

#define BNO_START_WRITE 0xaau
#define BNO_START_READ  0xaau
#define BNO_WRITE       0x00u
#define BNO_READ        0x01u
#define BNO_ACK_OK      0xbbu
#define BNO_REG_CHIP_ID 0x00u
#define BNO_REG_ACC     0x08u
#define BNO_REG_GYR_Z   0x16u
#define BNO_REG_OPR     0x3du
#define BNO_MODE_CONFIG 0x00u
#define BNO_MODE_NDOF   0x0cu
#define BNO_CHIP_ID     0xa0u

/**
 * @brief Write one BNO055 register over UART.
 *
 * @param reg Register address.
 * @param value Byte to write.
 * @return 0 on ACK, or -1 on timeout or error reply.
 */
static int bno_write(uint8_t reg, uint8_t value)
{
    uint8_t cmd[5];
    uint8_t ack0;
    uint8_t ack1;

    cmd[0] = BNO_START_WRITE;
    cmd[1] = BNO_WRITE;
    cmd[2] = reg;
    cmd[3] = 1;
    cmd[4] = value;
    imu_bus_write(cmd, 5);
    if (!imu_bus_read_byte(&ack0) || !imu_bus_read_byte(&ack1)) {
        return -1;
    }
    if (ack0 != 0xeeu || ack1 != 0x01u) {
        return -1;
    }
    return 0;
}

/**
 * @brief Read bytes from a BNO055 register over UART.
 *
 * @param reg Starting register address.
 * @param out Destination buffer. Must not be NULL.
 * @param len Number of bytes to read.
 * @return 0 on success, or -1 on timeout or error reply.
 */
static int bno_read(uint8_t reg, uint8_t *out, uint8_t len)
{
    uint8_t cmd[4];
    uint8_t hdr;
    uint8_t got;
    uint8_t i;

    cmd[0] = BNO_START_READ;
    cmd[1] = BNO_READ;
    cmd[2] = reg;
    cmd[3] = len;
    imu_bus_write(cmd, 4);
    if (!imu_bus_read_byte(&hdr)) {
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

    gpio_imu_reset(1);
    task_delay(20);
    gpio_imu_reset(0);
    task_delay(700);
    imu_bus_init();
    if (bno_read(BNO_REG_CHIP_ID, &id, 1) != 0 || id != BNO_CHIP_ID) {
        return -1;
    }
    if (bno_write(BNO_REG_OPR, BNO_MODE_CONFIG) != 0) {
        return -1;
    }
    task_delay(20);
    if (bno_write(BNO_REG_OPR, BNO_MODE_NDOF) != 0) {
        return -1;
    }
    task_delay(20);
    return 0;
}

/**
 * @brief Read gyro Z and accelerometer axes.
 *
 * @param out Destination sample. Must not be NULL.
 * @return 0 on success, or -1 on timeout or protocol error.
 */
int imu_read(struct imu_sample *out)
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
