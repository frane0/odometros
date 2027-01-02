#include "gpio.h"
#include "imu.h"
#include "irq.h"
#include "quad.h"

#include <stdint.h>

static uint32_t gpio_out;
static struct quad_sample fake_quad;

/**
 * @brief Initialize the platform external-interrupt controller.
 *
 * QEMU virt has no custom IRQ block. External IRQs stay unused.
 */
void irq_init(void)
{
}

/**
 * @brief Enable machine external interrupts in mie.
 *
 * The QEMU stub does not raise MEI, so this is a no-op.
 */
void irq_enable_cpu(void)
{
}

/**
 * @brief Handle one machine external interrupt.
 */
void irq_dispatch(void)
{
}

/**
 * @brief Enable or disable one custom-core IRQ source bit.
 *
 * @param bit Unused on QEMU.
 * @param enable Unused on QEMU.
 */
void irq_set_source(unsigned bit, int enable)
{
    (void)bit;
    (void)enable;
}

/**
 * @brief Initialize GPIO outputs to a known state.
 */
void gpio_init(void)
{
    gpio_out = 0;
}

/**
 * @brief Drive the BNO055 reset line.
 *
 * @param hold Non-zero holds the IMU in reset; zero releases it.
 */
void gpio_imu_reset(int hold)
{
    if (hold) {
        gpio_out |= (1u << GPIO_IMU_RESET_BIT);
    } else {
        gpio_out &= ~(1u << GPIO_IMU_RESET_BIT);
    }
}

/**
 * @brief Read the synchronized GPIO input pins.
 *
 * @return Always 0 on QEMU.
 */
uint32_t gpio_read_inputs(void)
{
    return 0;
}

/**
 * @brief Write the GPIO output register.
 *
 * @param value New output word.
 */
void gpio_write_outputs(uint32_t value)
{
    gpio_out = value;
}

/**
 * @brief Initialize the quadrature decoder and clear pending IRQs.
 */
void quad_init(void)
{
    fake_quad.count[0] = 0;
    fake_quad.count[1] = 0;
    fake_quad.error[0] = 0;
    fake_quad.error[1] = 0;
}

/**
 * @brief Enable quadrature interrupts on the platform IRQ controller.
 */
void quad_enable_irq(void)
{
}

/**
 * @brief Service a quadrature interrupt.
 */
void quad_irq(void)
{
}

/**
 * @brief Copy the latest wheel counts and error counters.
 *
 * QEMU has no encoders, so the stub slowly advances both wheels to give
 * the odometry task a non-zero path.
 *
 * @param out Destination sample. Must not be NULL.
 */
void quad_hw_read(struct quad_sample *out)
{
    fake_quad.count[0] += 2;
    fake_quad.count[1] += 2;
    *out = fake_quad;
}

/**
 * @brief Platform UART0/IMU bus initialization.
 */
void imu_bus_init(void)
{
}

/**
 * @brief Write bytes to the IMU UART.
 *
 * @param data Unused on QEMU.
 * @param len Unused on QEMU.
 */
void imu_bus_write(const uint8_t *data, uint32_t len)
{
    (void)data;
    (void)len;
}

/**
 * @brief Read one IMU UART byte with a short poll timeout.
 *
 * @param out Unused on QEMU.
 * @return Always 0 so the portable BNO055 driver is not used on QEMU.
 */
int imu_bus_read_byte(uint8_t *out)
{
    (void)out;
    return 0;
}

/**
 * @brief Drop any unread bytes waiting in the IMU UART RX FIFO.
 *
 * The QEMU stub has no IMU UART.
 */
void imu_bus_flush(void)
{
}

/**
 * @brief Reset and configure the IMU.
 *
 * @return Always 0 on the QEMU stub.
 */
int imu_init(void)
{
    return 0;
}

/**
 * @brief Read gyro Z and accelerometer axes.
 *
 * @param out Destination sample. Must not be NULL.
 * @return Always 0. Gyro and accel are zero.
 */
int imu_hw_read(struct imu_sample *out)
{
    out->gyro_z = 0;
    out->accel[0] = 0;
    out->accel[1] = 0;
    out->accel[2] = 0;
    out->ok = 1;
    return 0;
}

/**
 * @brief Read fused yaw, pitch, and roll.
 *
 * @param out Destination sample. Must not be NULL.
 * @return Always 0. Euler angles are zero.
 */
int imu_hw_read_euler(struct imu_euler *out)
{
    out->yaw = 0;
    out->pitch = 0;
    out->roll = 0;
    out->ok = 1;
    return 0;
}
