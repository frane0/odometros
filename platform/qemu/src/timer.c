#include "config.h"
#include "csr.h"
#include "memmap.h"
#include "timer.h"

#include <stdint.h>

static volatile uint32_t ticks;
static uint32_t interval;
static uint64_t next_deadline;

static inline void mmio_write32(uint32_t addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

static inline uint32_t mmio_read32(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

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

static void clint_set_mtimecmp(uint64_t value)
{
    mmio_write32(CLINT_MTIMECMP, 0xffffffffu);
    mmio_write32(CLINT_MTIMECMP + 4u, (uint32_t)(value >> 32));
    mmio_write32(CLINT_MTIMECMP, (uint32_t)value);
}

void timer_init(void)
{
    ticks = 0;
    interval = 0;
    clint_set_mtimecmp(~0ull);
}

void timer_start_tick(void)
{
    timer_start_periodic(QEMU_TIMEBASE_HZ / CONFIG_TICK_HZ);
}

void timer_start_periodic(uint32_t interval_cycles)
{
    interval = interval_cycles;
    next_deadline = clint_mtime() + interval;
    clint_set_mtimecmp(next_deadline);
    csr_set_mie(MIE_MTIE);
}

void timer_irq(void)
{
    ticks++;
    next_deadline += interval;
    clint_set_mtimecmp(next_deadline);
}

uint32_t timer_ticks(void)
{
    return ticks;
}
