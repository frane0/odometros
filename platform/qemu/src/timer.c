#include "config.h"
#include "csr.h"
#include "memmap.h"
#include "timer.h"

#include <stdint.h>

static volatile uint32_t ticks;
static uint32_t interval;
static uint64_t next_deadline;

/**
 * @brief Write a 32-bit value to a memory-mapped device register.
 *
 * @param addr Physical MMIO address. Must be 4-byte aligned.
 * @param value Word to store.
 */
static inline void mmio_write32(uint32_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

/**
 * @brief Read a 32-bit value from a memory-mapped device register.
 *
 * @param addr Physical MMIO address. Must be 4-byte aligned.
 * @return Word read from the device.
 */
static inline uint32_t mmio_read32(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

/**
 * @brief Read the 64-bit CLINT mtime register.
 *
 * Reads the high half, then the low half, then the high half again, and
 * retries if the high half changed so a wrap cannot produce a torn value.
 *
 * @return Current mtime in platform timer cycles.
 */
static uint64_t clint_mtime(void)
{
    uint32_t hi;
    uint32_t lo;
    uint32_t hi2;

    do {
        hi = mmio_read32(CLINT_MTIME + 4u);
        lo = mmio_read32(CLINT_MTIME);
        hi2 = mmio_read32(CLINT_MTIME + 4u);
    } while (hi != hi2);

    return ((uint64_t)hi << 32) | lo;
}

/**
 * @brief Program the 64-bit CLINT mtimecmp register.
 *
 * Writes a temporary all-ones low half first so a 32-bit store cannot
 * create a spurious match, then writes the high half and the real low half.
 *
 * @param value Absolute mtime deadline that should raise the timer interrupt.
 */
static void clint_set_mtimecmp(uint64_t value)
{
    mmio_write32(CLINT_MTIMECMP, 0xffffffffu);
    mmio_write32(CLINT_MTIMECMP + 4u, (uint32_t)(value >> 32));
    mmio_write32(CLINT_MTIMECMP, (uint32_t)value);
}

/**
 * @brief Reset the software tick counter and disarm the platform timer.
 *
 * Sets ticks and the programmed interval to zero and writes a far-future
 * compare value so no timer interrupt is pending.
 */
void timer_init(void)
{
    ticks = 0;
    interval = 0;
    clint_set_mtimecmp(~0ull);
}

/**
 * @brief Start the kernel tick at CONFIG_TICK_HZ.
 *
 * Converts the configured tick rate into platform cycles and calls
 * timer_start_periodic().
 */
void timer_start_tick(void)
{
    timer_start_periodic(QEMU_TIMEBASE_HZ / CONFIG_TICK_HZ);
}

/**
 * @brief Arm a periodic machine timer interrupt.
 *
 * Programs the first deadline at now + interval_cycles, stores the interval
 * for later IRQs, and enables the machine timer interrupt in mie.
 *
 * @param interval_cycles Number of platform timer cycles between ticks.
 */
void timer_start_periodic(uint32_t interval_cycles)
{
    interval = interval_cycles;
    next_deadline = clint_mtime() + interval;
    clint_set_mtimecmp(next_deadline);
    csr_set_mie(MIE_MTIE);
}

/**
 * @brief Handle one machine timer interrupt.
 *
 * Increments the software tick count and advances the compare deadline by
 * the programmed interval so the next interrupt stays periodic.
 */
void timer_irq(void)
{
    ticks++;
    next_deadline += interval;
    clint_set_mtimecmp(next_deadline);
}

/**
 * @brief Return the number of timer ticks since timer_init().
 *
 * @return Software tick count. Wraps at 2^32.
 */
uint32_t timer_ticks(void)
{
    return ticks;
}

/**
 * @brief Busy-wait for a number of kernel ticks using the hardware timer.
 *
 * Safe inside a trap handler because it polls mtime instead of sleeping
 * the current task. Used by the IMU driver while a syscall is in progress.
 *
 * @param ticks Number of kernel ticks to wait.
 */
void timer_spin_ticks(uint32_t ticks)
{
    uint64_t start = clint_mtime();
    uint64_t wait = ((uint64_t)ticks * (uint64_t)QEMU_TIMEBASE_HZ) /
                    (uint64_t)CONFIG_TICK_HZ;

    while ((clint_mtime() - start) < wait) {
    }
}
