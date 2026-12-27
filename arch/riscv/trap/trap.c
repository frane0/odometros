#include "bench.h"
#include "console.h"
#include "csr.h"
#include "irq.h"
#include "sched.h"
#include "timer.h"
#include "trap.h"

volatile uint32_t trap_time_sample;

/**
 * @brief Point mtvec at the assembly trap entry.
 *
 * Must run in machine mode before interrupts are enabled. trap_entry saves
 * a full trap_frame, calls trap_handler(), then restores and returns with
 * mret.
 */
void trap_init(void)
{
    /**
     * @brief Assembly trap entry that saves a trap_frame and calls trap_handler().
     *
     * Defined in arch/riscv/trap/trap.S.
     */
    extern void trap_entry(void);
    csr_write_mtvec((uint32_t)trap_entry);
}

/**
 * @brief Dispatch the current machine trap or interrupt.
 *
 * Timer interrupts increment the tick and run the scheduler. Machine
 * software and external interrupts are ignored. Illegal instructions are
 * logged and skipped. Environment calls from M-mode advance mepc by 4 so
 * yield, delay, exit, and mutex waits can resume. Any other cause is
 * logged and the hart spins.
 *
 * @param frame Saved register image for the interrupted context. mepc in
 *              this frame may be updated before trap_entry restores it.
 */
void trap_handler(struct trap_frame *frame)
{
    uint32_t cause = csr_read_mcause();

    if ((cause & MCAUSE_INT) != 0) {
        uint32_t irq = cause & 0xffu;

        if (irq == IRQ_MTI) {
            bench_on_timer(trap_time_sample, timer_deadline());
            timer_irq();
            sched_on_tick();
            return;
        }
        if (irq == IRQ_MSI) {
            return;
        }
        if (irq == IRQ_MEI) {
            irq_dispatch();
            return;
        }

        console_puts("unknown irq ");
        console_put_hex(cause);
        console_puts("\n");
        for (;;) {
        }
    }

    if (cause == EXC_ILLEGAL) {
        console_puts("illegal instruction caught mepc=");
        console_put_hex(frame->mepc);
        console_puts("\n");
        frame->mepc += 4;
        return;
    }

    if (cause == EXC_ECALL_M) {
        frame->mepc += 4;
        return;
    }

    console_puts("unhandled exception cause=");
    console_put_hex(cause);
    console_puts(" mepc=");
    console_put_hex(frame->mepc);
    console_puts(" mtval=");
    console_put_hex(csr_read_mtval());
    console_puts("\n");
    for (;;) {
    }
}
