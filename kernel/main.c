#include "config.h"
#include "console.h"
#include "csr.h"
#include "mutex.h"
#include "sched.h"
#include "task.h"
#include "timer.h"
#include "trap.h"

static struct mutex demo_lock;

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
 * @brief Low-priority demo task that prints "L".
 *
 * Takes demo_lock, prints, releases the lock, then delays 50 ticks.
 *
 * @param arg Unused.
 */
static void low_task(void *arg)
{
    (void)arg;
    for (;;) {
        mutex_lock(&demo_lock);
        console_puts("L\n");
        mutex_unlock(&demo_lock);
        task_delay(50);
    }
}

/**
 * @brief High-priority demo task that prints "H".
 *
 * Delays 120 ticks, then takes demo_lock and prints. Used to show
 * preemption and mutex priority inheritance against low_task.
 *
 * @param arg Unused.
 */
static void high_task(void *arg)
{
    (void)arg;
    for (;;) {
        task_delay(120);
        mutex_lock(&demo_lock);
        console_puts("H\n");
        mutex_unlock(&demo_lock);
    }
}

/**
 * @brief Round-robin demo task that prints "A".
 *
 * Shares CONFIG_PRIO_NORMAL with rr_b. Prints under demo_lock, then delays
 * 80 ticks.
 *
 * @param arg Unused.
 */
static void rr_a(void *arg)
{
    (void)arg;
    for (;;) {
        mutex_lock(&demo_lock);
        console_puts("A\n");
        mutex_unlock(&demo_lock);
        task_delay(80);
    }
}

/**
 * @brief Round-robin demo task that prints "B".
 *
 * Shares CONFIG_PRIO_NORMAL with rr_a. Prints under demo_lock, then delays
 * 80 ticks.
 *
 * @param arg Unused.
 */
static void rr_b(void *arg)
{
    (void)arg;
    for (;;) {
        mutex_lock(&demo_lock);
        console_puts("B\n");
        mutex_unlock(&demo_lock);
        task_delay(80);
    }
}

/**
 * @brief Kernel C entry point called from _start.
 *
 * Initializes the console, trap vector, tasks, scheduler, and demo mutex,
 * creates the phase-2 demo tasks, starts the tick, enables machine
 * interrupts, and enters the scheduler. Does not return.
 */
void kmain(void)
{
    console_init();
    trap_init();
    task_init();
    sched_init();
    mutex_init(&demo_lock);

    console_puts(CONFIG_BANNER);
    console_puts("\n");

    task_create("idle", idle_task, 0, CONFIG_PRIO_IDLE);
    task_create("low", low_task, 0, CONFIG_PRIO_LOW);
    task_create("rr_a", rr_a, 0, CONFIG_PRIO_NORMAL);
    task_create("rr_b", rr_b, 0, CONFIG_PRIO_NORMAL);
    task_create("high", high_task, 0, CONFIG_PRIO_HIGH);

    timer_init();
    timer_start_tick();
    csr_set_mstatus(MSTATUS_MIE);

    sched_start();
}
