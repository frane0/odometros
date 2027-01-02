#include "config.h"
#include "csr.h"
#include "pmp.h"
#include "sched.h"
#include "task.h"

#include <stdint.h>

/** PMP address-matching mode: TOR. */
#define PMP_A_TOR   (1u << 3)
/** PMP address-matching mode: NAPOT. */
#define PMP_A_NAPOT (3u << 3)
/** PMP read permission. */
#define PMP_R       (1u << 0)
/** PMP write permission. */
#define PMP_W       (1u << 1)
/** PMP execute permission. */
#define PMP_X       (1u << 2)

extern char _user_rx_start[];
extern char _user_rx_end[];

/**
 * @brief Write one PMP address CSR.
 *
 * @param index PMP entry in 0..3.
 * @param value Physical address bits [33:2].
 */
static void pmp_write_addr(unsigned index, uint32_t value)
{
    switch (index) {
    case 0:
        __asm__ volatile ("csrw pmpaddr0, %0" :: "r"(value));
        break;
    case 1:
        __asm__ volatile ("csrw pmpaddr1, %0" :: "r"(value));
        break;
    case 2:
        __asm__ volatile ("csrw pmpaddr2, %0" :: "r"(value));
        break;
    default:
        __asm__ volatile ("csrw pmpaddr3, %0" :: "r"(value));
        break;
    }
}

/**
 * @brief Encode a naturally aligned NAPOT region.
 *
 * @param base Region start. Must be aligned to size.
 * @param size Region length in bytes. Must be a power of two and at least 8.
 * @return Value to write to pmpaddrN.
 */
static uint32_t pmp_napot_addr(uint32_t base, uint32_t size)
{
    return (base >> 2) | ((size >> 3) - 1u);
}

/**
 * @brief Return 1 if [addr, addr+len) lies entirely inside [lo, hi).
 *
 * @param addr Start of the candidate range.
 * @param len Byte count.
 * @param lo Inclusive lower bound.
 * @param hi Exclusive upper bound.
 * @return 1 if the range is inside the window, otherwise 0.
 */
static int range_inside(uint32_t addr, uint32_t len, uint32_t lo, uint32_t hi)
{
    uint32_t end;

    if (len == 0) {
        return 1;
    }
    end = addr + len;
    if (end < addr) {
        return 0;
    }
    return addr >= lo && end <= hi;
}

/**
 * @brief Record the user RX window exported by the linker.
 *
 * Must run in machine mode before the first U-mode task is entered.
 * Also enables the cycle, time, and instret counters for U-mode.
 */
void pmp_init(void)
{
    __asm__ volatile ("csrw pmpcfg0, zero");
    pmp_write_addr(0, 0);
    pmp_write_addr(1, 0);
    pmp_write_addr(2, 0);
    pmp_write_addr(3, 0);
    csr_write_mcounteren(7u);
}

/**
 * @brief Program the four PMP entries for one task and return to it.
 *
 * U-mode tasks receive execute access to the shared user text/rodata
 * window and read/write access to their own 1 KiB stack. Machine-mode
 * tasks are left unrestricted because unlocked PMP entries do not bind M.
 * Entries are never locked so they can be rewritten on every switch.
 *
 * @param task Task that is about to run. Must not be NULL.
 */
void pmp_apply(const struct tcb *task)
{
    uint32_t cfg;
    uint32_t rx_lo = (uint32_t)_user_rx_start;
    uint32_t rx_hi = (uint32_t)_user_rx_end;
    uint32_t stack_lo;

    if (task == 0) {
        return;
    }

    if (task->priv == TASK_PRIV_M) {
        __asm__ volatile ("csrw pmpcfg0, zero");
        return;
    }

    stack_lo = (uint32_t)task->stack;
    pmp_write_addr(0, rx_lo >> 2);
    pmp_write_addr(1, rx_hi >> 2);
    pmp_write_addr(2, pmp_napot_addr(stack_lo, CONFIG_TASK_STACK_SIZE));
    pmp_write_addr(3, 0);

    cfg = 0;
    cfg |= (uint32_t)(PMP_A_TOR | PMP_R | PMP_X) << 8;
    cfg |= (uint32_t)(PMP_A_NAPOT | PMP_R | PMP_W) << 16;
    __asm__ volatile ("csrw pmpcfg0, %0" :: "r"(cfg));
}

/**
 * @brief Program PMP for the task that the scheduler has selected.
 *
 * Uses sched_current. Safe to call from the trap return path.
 */
void pmp_apply_current(void)
{
    if (sched_current != 0) {
        pmp_apply(sched_current);
    }
}

/**
 * @brief Return non-zero if [addr, addr+len) is readable by the task.
 *
 * Machine-mode tasks may read any address. U-mode tasks may read their
 * own stack or the shared user RX window.
 *
 * @param task Calling task. Must not be NULL.
 * @param addr Start of the range.
 * @param len Byte count. Zero is treated as valid.
 * @return 1 if the range is allowed, otherwise 0.
 */
int pmp_user_readable(const struct tcb *task, uint32_t addr, uint32_t len)
{
    uint32_t stack_lo;
    uint32_t stack_hi;

    if (task == 0) {
        return 0;
    }
    if (task->priv == TASK_PRIV_M) {
        return 1;
    }

    stack_lo = (uint32_t)task->stack;
    stack_hi = stack_lo + CONFIG_TASK_STACK_SIZE;
    if (range_inside(addr, len, stack_lo, stack_hi)) {
        return 1;
    }
    return range_inside(addr, len, (uint32_t)_user_rx_start,
                        (uint32_t)_user_rx_end);
}

/**
 * @brief Return non-zero if [addr, addr+len) is writable by the task.
 *
 * Machine-mode tasks may write any address. U-mode tasks may write only
 * their own stack.
 *
 * @param task Calling task. Must not be NULL.
 * @param addr Start of the range.
 * @param len Byte count. Zero is treated as valid.
 * @return 1 if the range is allowed, otherwise 0.
 */
int pmp_user_writable(const struct tcb *task, uint32_t addr, uint32_t len)
{
    uint32_t stack_lo;

    if (task == 0) {
        return 0;
    }
    if (task->priv == TASK_PRIV_M) {
        return 1;
    }

    stack_lo = (uint32_t)task->stack;
    return range_inside(addr, len, stack_lo, stack_lo + CONFIG_TASK_STACK_SIZE);
}
