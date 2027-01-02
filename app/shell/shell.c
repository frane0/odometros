#include "config.h"
#include "console.h"
#include "demo.h"
#include "enctest.h"
#include "imutest.h"
#include "iso.h"
#include "kconsole.h"
#include "odometry.h"
#include "shell.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

#define SHELL_LINE_MAX 64
#define SHELL_CTRL_C   0x03

/**
 * @brief Compare two NUL-terminated strings.
 *
 * @param a First string. Must not be NULL.
 * @param b Second string. Must not be NULL.
 * @return 1 if the strings are equal, otherwise 0.
 */
static int str_eq(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

/**
 * @brief Print the shell prompt.
 */
static void shell_prompt(void)
{
    kconsole_puts("> ");
}

/**
 * @brief Print the list of supported commands.
 */
static void cmd_help(void)
{
    kconsole_puts("commands:\n");
    kconsole_puts("  help    show this list\n");
    kconsole_puts("  ps      list tasks\n");
    kconsole_puts("  uptime  show tick count\n");
    kconsole_puts("  high    start the high demo task\n");
    kconsole_puts("  low     start the low demo task\n");
    kconsole_puts("  rr_a    start the rr_a demo task\n");
    kconsole_puts("  rr_b    start the rr_b demo task\n");
    kconsole_puts("  odom    start the odometry task\n");
    kconsole_puts("  enc     start the encoder test task\n");
    kconsole_puts("  imu     start the IMU test task\n");
    kconsole_puts("  iso     run the PMP isolation matrix\n");
    kconsole_puts("  Ctrl+C  stop demo, odometry, encoder, and IMU tasks\n");
}

/**
 * @brief Print the task table.
 *
 * Unused slots are skipped. Priority is the current value, which may be
 * boosted while a mutex is held.
 */
static void cmd_ps(void)
{
    uint8_t i;

    kconsole_puts("id  name    prio  priv  state\n");
    for (i = 0; i < CONFIG_MAX_TASKS; i++) {
        struct tcb *task = task_get(i);

        if (task == 0 || task->state == TASK_UNUSED) {
            continue;
        }
        kconsole_put_u32(task->id);
        kconsole_puts("   ");
        kconsole_puts(task->name != 0 ? task->name : "?");
        kconsole_puts("    ");
        kconsole_put_u32(task->priority);
        kconsole_puts("     ");
        kconsole_puts(task_priv_name(task->priv));
        kconsole_puts("     ");
        kconsole_puts(task_state_name(task->state));
        kconsole_puts("\n");
    }
}

/**
 * @brief Print the kernel tick count.
 *
 * With CONFIG_TICK_HZ = 1000, ticks are also milliseconds since boot.
 */
static void cmd_uptime(void)
{
    kconsole_puts("ticks ");
    kconsole_put_u32(time_ticks());
    kconsole_puts("\n");
}

/**
 * @brief Start a demo program named by the command line.
 *
 * @param name Program name, for example "high". Must not be NULL.
 */
static void cmd_start(const char *name)
{
    int id = demo_start(name);

    if (id == -1) {
        kconsole_puts("unknown command: ");
        kconsole_puts(name);
        kconsole_puts("\n");
        return;
    }
    if (id == -2) {
        kconsole_puts(name);
        kconsole_puts(" already running\n");
        return;
    }
    if (id < 0) {
        kconsole_puts("task table full\n");
        return;
    }
    kconsole_puts("started ");
    kconsole_puts(name);
    kconsole_puts(" id=");
    kconsole_put_u32((uint32_t)id);
    kconsole_puts("\n");
    task_yield();
}

/**
 * @brief Handle Ctrl+C: cancel the current line and stop demo tasks.
 *
 * Prints ^C, kills high/low/rr_a/rr_b if they are running, and leaves
 * idle and shell alive.
 *
 * @param len Current input length. Cleared by the caller after return.
 */
static void shell_interrupt(uint32_t *len)
{
    int killed;

    kconsole_puts("^C\n");
    killed = demo_kill_all();
    killed += odometry_stop();
    killed += enctest_stop();
    killed += imutest_stop();
    if (killed > 0) {
        kconsole_puts("stopped ");
        kconsole_put_u32((uint32_t)killed);
        kconsole_puts(" task(s)\n");
    }
    *len = 0;
    shell_prompt();
}

/**
 * @brief Dispatch one completed input line.
 *
 * @param line NUL-terminated command text. Must not be NULL.
 */
static void shell_exec(const char *line)
{
    if (line[0] == '\0') {
        return;
    }
    if (str_eq(line, "help")) {
        cmd_help();
        return;
    }
    if (str_eq(line, "ps")) {
        cmd_ps();
        return;
    }
    if (str_eq(line, "uptime")) {
        cmd_uptime();
        return;
    }
    if (str_eq(line, "high") || str_eq(line, "low") ||
        str_eq(line, "rr_a") || str_eq(line, "rr_b")) {
        cmd_start(line);
        return;
    }
    if (str_eq(line, "enc")) {
        int id = enctest_start();

        if (id == -2) {
            kconsole_puts("enc already running\n");
        } else if (id < 0) {
            kconsole_puts("task table full\n");
        } else {
            kconsole_puts("started enc\n");
            task_yield();
        }
        return;
    }
    if (str_eq(line, "odom")) {
        int id = odometry_start();

        if (id == -2) {
            kconsole_puts("odom already running\n");
        } else if (id == -4) {
            kconsole_puts("imu test is running\n");
        } else if (id < 0) {
            kconsole_puts("task table full\n");
        } else {
            kconsole_puts("started odom\n");
            task_yield();
        }
        return;
    }
    if (str_eq(line, "iso")) {
        iso_run();
        return;
    }
    if (str_eq(line, "imu")) {
        int id = imutest_start();

        if (id == -2) {
            kconsole_puts("imu already running\n");
        } else if (id == -4) {
            kconsole_puts("odom is running\n");
        } else if (id < 0) {
            kconsole_puts("task table full\n");
        } else {
            kconsole_puts("started imu\n");
            task_yield();
        }
        return;
    }
    kconsole_puts("unknown command: ");
    kconsole_puts(line);
    kconsole_puts("\n");
}

/**
 * @brief M-mode UART shell task.
 *
 * Polls the console for input, echoes characters, starts demo tasks by
 * name, and treats Ctrl+C as an interrupt. Other tasks keep running
 * because the shell delays when the RX FIFO is empty.
 *
 * @param arg Unused.
 */
void shell_task(void *arg)
{
    char line[SHELL_LINE_MAX];
    uint32_t len = 0;
    char c;

    (void)arg;
    kconsole_puts("shell ready\n");
    shell_prompt();

    for (;;) {
        if (!console_try_getc(&c)) {
            task_delay(1);
            continue;
        }

        if ((unsigned char)c == SHELL_CTRL_C) {
            shell_interrupt(&len);
            continue;
        }

        if (c == '\r' || c == '\n') {
            kconsole_puts("\n");
            line[len] = '\0';
            shell_exec(line);
            len = 0;
            shell_prompt();
            continue;
        }

        if (c == '\b' || c == 0x7f) {
            if (len > 0) {
                len--;
                kconsole_puts("\b \b");
            }
            continue;
        }

        if (len + 1u < SHELL_LINE_MAX && c >= 32 && c < 127) {
            line[len++] = c;
            kconsole_putc(c);
        }
    }
}
