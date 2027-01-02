#include "irq.h"
#include "memmap.h"
#include "quad.h"

#include <stdint.h>

static volatile struct quad_sample latest;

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
 * @brief Capture the current hardware counters into latest.
 */
static void quad_snapshot(void)
{
    latest.count[0] = (int32_t)mmio_read32(CUSTOM_QUAD_BASE + 0x0u);
    latest.count[1] = (int32_t)mmio_read32(CUSTOM_QUAD_BASE + 0x4u);
    latest.error[0] = mmio_read32(CUSTOM_QUAD_BASE + 0x8u);
    latest.error[1] = mmio_read32(CUSTOM_QUAD_BASE + 0xcu);
}

/**
 * @brief Initialize the quadrature decoder and clear pending IRQs.
 */
void quad_init(void)
{
    mmio_write32(CUSTOM_QUAD_BASE + 0x10u, 0xfu);
    quad_snapshot();
}

/**
 * @brief Enable quadrature interrupts on the platform IRQ controller.
 */
void quad_enable_irq(void)
{
    irq_set_source(3, 1);
    irq_set_source(4, 1);
}

/**
 * @brief Service a quadrature interrupt.
 *
 * Follows the hardware order: read counts, read irq_status, W1C clear,
 * then read counts again if needed.
 */
void quad_irq(void)
{
    uint32_t status;

    quad_snapshot();
    status = mmio_read32(CUSTOM_QUAD_BASE + 0x10u);
    mmio_write32(CUSTOM_QUAD_BASE + 0x10u, status);
    quad_snapshot();
}

/**
 * @brief Copy the latest wheel counts and error counters.
 *
 * If interrupts are late, the hardware counters are still current, so this
 * also refreshes the snapshot from MMIO.
 *
 * @param out Destination sample. Must not be NULL.
 */
void quad_hw_read(struct quad_sample *out)
{
    quad_snapshot();
    *out = latest;
}
