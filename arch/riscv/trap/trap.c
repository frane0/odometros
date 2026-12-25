#include "console.h"
#include "csr.h"
#include "sched.h"
#include "timer.h"
#include "trap.h"

void trap_init(void)
{
    extern void trap_entry(void);
    csr_write_mtvec((uint32_t)trap_entry);
}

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
