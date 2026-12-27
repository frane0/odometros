#include "bench.h"
#include "config.h"
#include "console.h"
#include "csr.h"
#include "demo.h"
#include "gpio.h"
#include "irq.h"
#include "kconsole.h"
#include "sched.h"
#include "shell.h"
#include "task.h"
#include "timer.h"
#include "trap.h"

/**
 * @brief Idle task that never blocks.
 *
 * Runs at CONFIG_PRIO_IDLE so it is selected only when every other task is
 * blocked. The empty loop is required because this platform has no WFI.
 *
 * @param arg Unused.
 */
static void idle_task(void *arg)
{
    (void)arg;
    for (;;) {
    }
}

/**
 * @brief Kernel C entry point called from _start.
 *
 * Initializes the console, trap vector, tasks, scheduler, and demo state,
 * creates only the idle and shell tasks, starts the tick, enables machine
 * interrupts, and enters the scheduler. Demo programs are started later
 * from the shell. Does not return.
 */
void kmain(void)
{
    console_init();
    trap_init();
    task_init();
    sched_init();
    demo_init();
    bench_init();
    gpio_init();
    irq_init();
    kconsole_init();

    console_puts(CONFIG_BANNER);
    console_puts("\n");

    task_create("idle", idle_task, 0, CONFIG_PRIO_IDLE);
    task_create("shell", shell_task, 0, CONFIG_PRIO_HIGH);

    timer_init();
    timer_start_tick();
    csr_set_mstatus(MSTATUS_MIE);

    sched_start();
}
