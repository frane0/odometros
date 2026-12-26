#include "gpio.h"
#include "memmap.h"

#include <stdint.h>

/**
 * @brief Read a 32-bit MMIO register.
 *
 * @param addr Physical address.
 * @return Register value.
 */
static uint32_t mmio_read32(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

/**
 * @brief Write a 32-bit MMIO register.
 *
 * @param addr Physical address.
 * @param value Word to store.
 */
static void mmio_write32(uint32_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

/**
 * @brief Initialize GPIO outputs to a known state.
 *
 * Leaves the IMU released from reset, matching the hardware reset value.
 */
void gpio_init(void)
{
    mmio_write32(CUSTOM_GPIO_BASE, 0);
}

/**
 * @brief Drive the BNO055 reset line.
 *
 * @param hold Non-zero holds the IMU in reset; zero releases it.
 */
void gpio_imu_reset(int hold)
{
    uint32_t value = mmio_read32(CUSTOM_GPIO_BASE);

    if (hold) {
        value |= (1u << GPIO_IMU_RESET_BIT);
    } else {
        value &= ~(1u << GPIO_IMU_RESET_BIT);
    }
    mmio_write32(CUSTOM_GPIO_BASE, value);
}

/**
 * @brief Read the synchronized GPIO input pins.
 *
 * @return Raw gpio_in value.
 */
uint32_t gpio_read_inputs(void)
{
    return mmio_read32(CUSTOM_GPIO_BASE + 4u);
}

/**
 * @brief Write the GPIO output register.
 *
 * @param value New output word.
 */
void gpio_write_outputs(uint32_t value)
{
    mmio_write32(CUSTOM_GPIO_BASE, value);
}
