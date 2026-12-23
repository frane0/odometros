#include "console.h"
#include "csr.h"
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
            console_puts("tick ");
            console_put_u32(timer_ticks());
            console_puts("\n");
            return;
        }
        if (irq == IRQ_MSI) {
            console_puts("msi\n");
            return;
        }
        if (irq == IRQ_MEI) {
            console_puts("mei\n");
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
        console_puts(" mtval=");
        console_put_hex(csr_read_mtval());
        console_puts("\n");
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
