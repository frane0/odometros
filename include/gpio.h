#ifndef ODOMETROS_GPIO_H
#define ODOMETROS_GPIO_H

#include <stdint.h>

/** GPIO bit that holds BNO055 in reset when set. */
#define GPIO_IMU_RESET_BIT 31u

/**
 * @brief Initialize GPIO outputs to a known state.
 *
 * Leaves the IMU released from reset, matching the hardware reset value.
 */
void gpio_init(void);

/**
 * @brief Drive the BNO055 reset line.
 *
 * @param hold Non-zero holds the IMU in reset; zero releases it.
 */
void gpio_imu_reset(int hold);

/**
 * @brief Read the synchronized GPIO input pins.
 *
 * @return Raw gpio_in value. Switches are bits [17:0], keys [20:18].
 */
uint32_t gpio_read_inputs(void);

/**
 * @brief Write the GPIO output register.
 *
 * @param value New output word. Bit 31 is the IMU reset hold bit.
 */
void gpio_write_outputs(uint32_t value);

#endif
