#include "config.h"
#include "console.h"
#include "csr.h"
#include "timer.h"
#include "trap.h"

void kmain(void)
{
    console_init();
    trap_init();

    console_puts(CONFIG_BANNER);
    console_puts("\n");

    console_puts("trigger illegal\n");
    __asm__ volatile (".word 0xffffffff");
    console_puts("resumed after illegal\n");

    timer_init();
    timer_start_periodic(CONFIG_PHASE1_TICK_CYCLES);
    csr_set_mstatus(MSTATUS_MIE);
    console_puts("timer armed\n");

    for (;;) {
    }
}
