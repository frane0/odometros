#include "config.h"
#include "console.h"
#include "csr.h"
#include "mutex.h"
#include "sched.h"
#include "task.h"
#include "timer.h"
#include "trap.h"

static struct mutex demo_lock;

static void idle_task(void *arg)
{
    (void)arg;
    for (;;) {
    }
}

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
