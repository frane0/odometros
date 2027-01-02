#include "config.h"
#include "console.h"
#include "csr.h"
#include "demo.h"
#include "gpio.h"
#include "irq.h"
#include "kconsole.h"
#include "pmp.h"
#include "quad.h"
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
 * The body is placed in user text so the idle task can run in U-mode.
 *
 * @param arg Unused.
 */
static void idle_task(void *arg) __attribute__((section(".utext")));

static void idle_task(void *arg)
{
    (void)arg;
    for (;;) {
    }
}

/**
 * @brief Kernel C entry point called from _start.
 *
 * Initializes the console, trap vector, PMP, tasks, scheduler, drivers,
 * creates the U-mode idle task and the M-mode shell, starts the tick,
 * enables machine interrupts, and enters the scheduler. Demo programs are
 * started later from the shell. Does not return.
 */
void kmain(void)
{
    console_init();
    trap_init();
    pmp_init();
    task_init();
    sched_init();
    demo_init();
    gpio_init();
    irq_init();
    quad_init();
    quad_enable_irq();
    irq_enable_cpu();
    kconsole_init();

    console_puts(CONFIG_BANNER);
    console_puts("\n");

    task_create("idle", idle_task, 0, CONFIG_PRIO_IDLE);
    task_create_priv("shell", shell_task, 0, CONFIG_PRIO_HIGH, TASK_PRIV_M);

    timer_init();
    timer_start_tick();
    csr_set_mstatus(MSTATUS_MIE);

    sched_start();
}
