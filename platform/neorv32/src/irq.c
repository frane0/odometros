#include "csr.h"
#include "irq.h"
#include "memmap.h"
#include "quad.h"

#include <stdint.h>

/**
 * @brief Read a 32-bit MMIO register.
 *
 * @param addr Physical address. Must be 4-byte aligned.
 * @return Register value.
 */
static uint32_t mmio_read32(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

/**
 * @brief Write a 32-bit MMIO register.
 *
 * @param addr Physical address. Must be 4-byte aligned.
 * @param value Word to store.
 */
static void mmio_write32(uint32_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

/**
 * @brief Initialize the platform external-interrupt controller.
 *
 * Disables every source and clears the software interrupt bit.
 */
void irq_init(void)
{
    mmio_write32(IRQ_ENABLE, 0);
    mmio_write32(IRQ_MSIP, 0);
}

/**
 * @brief Enable machine external interrupts in mie.
 */
void irq_enable_cpu(void)
{
    csr_set_mie(MIE_MEIE);
}

/**
 * @brief Enable or disable one custom-core IRQ source bit.
 *
 * @param bit Source bit in the IRQ enable register.
 * @param enable Non-zero to enable the source.
 */
void irq_set_source(unsigned bit, int enable)
{
    uint32_t mask = 1u << bit;
    uint32_t value = mmio_read32(IRQ_ENABLE);

    if (enable) {
        value |= mask;
    } else {
        value &= ~mask;
    }
    mmio_write32(IRQ_ENABLE, value);
}

/**
 * @brief Handle one machine external interrupt.
 *
 * Encoder sources are dispatched to the quadrature driver. UART sources
 * are left for a later interrupt-driven console.
 */
void irq_dispatch(void)
{
    uint32_t pending = mmio_read32(IRQ_PENDING);

    if ((pending & ((1u << 3) | (1u << 4))) != 0) {
        quad_irq();
    }
}
