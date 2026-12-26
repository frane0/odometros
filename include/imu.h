#ifndef ODOMETROS_IMU_H
#define ODOMETROS_IMU_H

#include <stdint.h>

/**
 * One IMU sample used by odometry.
 */
struct imu_sample {
    int16_t gyro_z;   /**< Raw gyro Z. BNO055 default is 16 LSB per deg/s. */
    int16_t accel[3]; /**< Raw accel X/Y/Z. */
    int ok;           /**< Non-zero if the last read succeeded. */
};

/**
 * @brief Reset and configure the IMU.
 *
 * On the custom core this talks to the BNO055 over the bus selected by
 * CONFIG_IMU_BUS. On QEMU it installs a stub that returns zeros.
 *
 * @return 0 on success, or -1 if the sensor did not respond.
 */
int imu_init(void);

/**
 * @brief Read gyro Z and accelerometer axes.
 *
 * @param out Destination sample. Must not be NULL.
 * @return 0 on success, or -1 on timeout or protocol error.
 */
int imu_read(struct imu_sample *out);

/**
 * @brief Platform UART0/IMU bus initialization.
 */
void imu_bus_init(void);

/**
 * @brief Write bytes to the IMU UART.
 *
 * @param data Bytes to send. Must not be NULL.
 * @param len Number of bytes.
 */
void imu_bus_write(const uint8_t *data, uint32_t len);

/**
 * @brief Read one IMU UART byte with a short poll timeout.
 *
 * @param out Destination byte. Must not be NULL.
 * @return 1 if a byte was read, or 0 on timeout.
 */
int imu_bus_read_byte(uint8_t *out);

#endif
