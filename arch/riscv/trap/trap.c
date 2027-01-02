#include "console.h"
#include "csr.h"
#include "irq.h"
#include "sched.h"
#include "syscall.h"
#include "task.h"
#include "timer.h"
#include "trap.h"

#include <stdint.h>

/** Saved frame pointer used when a trap occurs before a task is current. */
uint32_t trap_frame_sp;

/** Dedicated machine stack used while C trap handlers run. */
static uint8_t kernel_trap_stack[2048] __attribute__((aligned(16)));

/**
 * @brief Install the kernel IRQ stack used while traps are handled.
 *
 * Writes the top of the dedicated machine stack into mscratch. Must run
 * before the first interrupt or syscall.
 */
void trap_set_kernel_stack(void)
{
    uint32_t top = (uint32_t)(kernel_trap_stack + sizeof(kernel_trap_stack));

    csr_write_mscratch(top);
}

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

    trap_set_kernel_stack();
    csr_write_mtvec((uint32_t)trap_entry);
}

/**
 * @brief Halt the hart after logging a machine-mode fault.
 *
 * @param cause Trap cause.
 * @param frame Saved register image. Must not be NULL.
 */
static void trap_halt(uint32_t cause, const struct trap_frame *frame)
{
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

/**
 * @brief Kill a U-mode task after a privilege or PMP fault.
 *
 * Logs the cause and faulting address, then marks the current task unused
 * unless it is idle. The shell stays alive so isolation tests can continue.
 *
 * @param cause Trap cause.
 * @param frame Saved register image. Must not be NULL.
 */
static void trap_kill_user(uint32_t cause, const struct trap_frame *frame)
{
    struct tcb *self = task_current();

    console_puts("u-fault cause=");
    console_put_hex(cause);
    console_puts(" mepc=");
    console_put_hex(frame->mepc);
    console_puts(" mtval=");
    console_put_hex(csr_read_mtval());
    if (self != 0 && self->name != 0) {
        console_puts(" task=");
        console_puts(self->name);
    }
    console_puts("\n");
    task_fault_kill();
}

/**
 * @brief Return non-zero if the trapped context was running in U-mode.
 *
 * mstatus.MPP holds the previous privilege after a trap into M-mode.
 *
 * @param frame Saved register image. Must not be NULL.
 * @return 1 if MPP is U, otherwise 0.
 */
static int trap_from_user(const struct trap_frame *frame)
{
    return ((frame->mstatus >> 11) & 3u) == 0u;
}

/**
 * @brief Dispatch the current machine trap or interrupt.
 *
 * Timer interrupts increment the tick and run the scheduler. Environment
 * calls from U-mode or M-mode are treated as syscalls. Access faults and
 * illegal instructions from U-mode kill the faulting task. The same faults
 * from M-mode halt the hart.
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

    if (cause == EXC_ECALL_U || cause == EXC_ECALL_M) {
        syscall_dispatch(frame);
        return;
    }

    if (trap_from_user(frame) &&
        (cause == EXC_INSN_ACCESS || cause == EXC_ILLEGAL ||
         cause == EXC_LOAD_ACCESS || cause == EXC_STORE_ACCESS ||
         cause == EXC_INSN_MISALIGN || cause == EXC_LOAD_MISALIGN ||
         cause == EXC_STORE_MISALIGN || cause == EXC_BREAKPOINT)) {
        trap_kill_user(cause, frame);
        return;
    }

    trap_halt(cause, frame);
}
