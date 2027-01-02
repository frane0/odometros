#include "config.h"
#include "iso.h"
#include "kconsole.h"
#include "memmap.h"
#include "quad.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

extern uint8_t user_stacks[CONFIG_MAX_TASKS][CONFIG_TASK_STACK_SIZE];
extern struct tcb *sched_current;

/**
 * @brief Kernel entry used as a forbidden fetch target.
 */
void kmain(void);

/**
 * @brief Wait until a named task has left the task table.
 *
 * @param name Task name to wait for. Must not be NULL.
 */
static void iso_wait_gone(const char *name)
{
    uint32_t spins = 0;

    while (task_find(name) != 0 && spins < 2000u) {
        task_delay(1);
        spins++;
    }
}

/**
 * @brief Print one isolation result line.
 *
 * @param name Test name. Must not be NULL.
 * @param pass Non-zero if the test succeeded.
 */
static void iso_report(const char *name, int pass)
{
    kconsole_puts(pass ? "iso PASS " : "iso FAIL ");
    kconsole_puts(name);
    kconsole_puts("\n\n");
}

/**
 * @brief Authorized U-mode task: own stack, own code, and syscalls.
 *
 * @param arg Unused.
 */
static void iso_ok_task(void *arg)
{
    volatile uint32_t slot = 0x12345678u;
    struct quad_sample sample;

    (void)arg;
    slot = slot + 1u;
    if (slot != 0x12345679u) {
        kconsole_puts("iso_ok stack mismatch\n");
        return;
    }
    quad_read(&sample);
    kconsole_puts("iso_ok alive\n");
    task_delay(2);
}

/**
 * @brief Store to another task's stack. Expected to take a store fault.
 *
 * @param arg Unused.
 */
static void iso_stack_task(void *arg)
{
    volatile uint32_t *other = (volatile uint32_t *)user_stacks[0];

    (void)arg;
    *other = 0x55u;
    kconsole_puts("iso_stack leaked\n");
}

/**
 * @brief Load from kernel BSS. Expected to take a load fault.
 *
 * @param arg Unused.
 */
static void iso_bss_task(void *arg)
{
    volatile uint32_t *kernel = (volatile uint32_t *)&sched_current;

    (void)arg;
    (void)*kernel;
    kconsole_puts("iso_bss leaked\n");
}

/**
 * @brief Store to the console UART. Expected to take a store fault.
 *
 * @param arg Unused.
 */
static void iso_mmio_task(void *arg)
{
#ifdef QEMU_UART0_BASE
    volatile uint32_t *uart = (volatile uint32_t *)QEMU_UART0_BASE;
#else
    volatile uint32_t *uart = (volatile uint32_t *)CUSTOM_CONSOLE_BASE;
#endif

    (void)arg;
    *uart = 0x41u;
    kconsole_puts("iso_mmio leaked\n");
}

/**
 * @brief Fetch a kernel function. Expected to take an instruction fault.
 *
 * @param arg Unused.
 */
static void iso_fetch_task(void *arg)
{
    void (*kernel_fn)(void) = kmain;

    (void)arg;
    kernel_fn();
    kconsole_puts("iso_fetch leaked\n");
}

/**
 * @brief Write a machine CSR from U-mode. Expected to take an illegal instruction.
 *
 * @param arg Unused.
 */
static void iso_csr_task(void *arg)
{
    (void)arg;
    __asm__ volatile ("csrw pmpcfg0, zero");
    kconsole_puts("iso_csr leaked\n");
}

/**
 * @brief Start one U-mode isolation task and wait until it disappears.
 *
 * @param name Task name. Must not be NULL.
 * @param entry Task body. Must not be NULL.
 * @return 1 if the task was created and later left the table, otherwise 0.
 */
static int iso_run_task(const char *name, void (*entry)(void *))
{
    int id = task_create(name, entry, 0, CONFIG_PRIO_NORMAL);

    if (id < 0) {
        return 0;
    }
    task_delay(1);
    iso_wait_gone(name);
    return task_find(name) == 0;
}

/**
 * @brief Run the H1 isolation matrix from the machine-mode shell.
 *
 * Starts one authorized U-mode task and several faulting U-mode tasks,
 * waits for each to finish or be killed, and prints PASS or FAIL lines.
 */
void iso_run(void)
{
    int pass;

    kconsole_puts("iso start\n");

    pass = iso_run_task("iso_ok", iso_ok_task);
    iso_report("authorized", pass);

    pass = iso_run_task("iso_stk", iso_stack_task);
    iso_report("other-stack", pass);

    pass = iso_run_task("iso_bss", iso_bss_task);
    iso_report("kernel-bss", pass);

    pass = iso_run_task("iso_mmio", iso_mmio_task);
    iso_report("mmio", pass);

    pass = iso_run_task("iso_x", iso_fetch_task);
    iso_report("kernel-fetch", pass);

    pass = iso_run_task("iso_csr", iso_csr_task);
    iso_report("csr", pass);

    kconsole_puts("iso done\n");
}
