#include "config.h"
#include "enctest.h"
#include "kconsole.h"
#include "quad.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

/** Output-shaft counts per revolution for a 30:1 Pololu 2823 with x4 decode. */
#define ENCTEST_COUNTS_PER_REV 1920
/** Telemetry period in kernel ticks. */
#define ENCTEST_PERIOD_TICKS 200u

/**
 * @brief Print a signed integer under the console lock.
 *
 * @param value Number to print.
 */
static void print_i32(int32_t value)
{
    if (value < 0) {
        kconsole_puts("-");
        kconsole_put_u32((uint32_t)(-value));
    } else {
        kconsole_put_u32((uint32_t)value);
    }
}

/**
 * @brief Start the encoder bring-up task if it is not already running.
 *
 * @return Task id on success, -2 if already running, or -3 if the task
 *         table is full.
 */
int enctest_start(void)
{
    if (task_find("enc") != 0) {
        return -2;
    }
    return task_create("enc", enctest_task, 0, CONFIG_PRIO_NORMAL);
}

/**
 * @brief Stop the encoder bring-up task if it is running.
 *
 * @return 1 if a task was stopped, otherwise 0.
 */
int enctest_stop(void)
{
    struct tcb *task = task_find("enc");

    if (task == 0) {
        return 0;
    }
    return task_kill(task->id) == 0 ? 1 : 0;
}

/**
 * @brief Encoder test task body.
 *
 * Periodically reads both quadrature channels, prints raw counts, deltas,
 * error counters, and the accumulated output-shaft revolutions of ENC0.
 *
 * @param arg Unused.
 */
void enctest_task(void *arg)
{
    struct quad_sample sample;
    int32_t prev0 = 0;
    int32_t prev1 = 0;

    (void)arg;
    quad_init();
    quad_read(&sample);
    prev0 = sample.count[0];
    prev1 = sample.count[1];
    kconsole_puts("enc test started, turn the ENC0 shaft\n");

    for (;;) {
        int32_t delta0;
        int32_t delta1;
        int32_t rev_milli;

        task_delay(ENCTEST_PERIOD_TICKS);
        quad_read(&sample);
        delta0 = sample.count[0] - prev0;
        delta1 = sample.count[1] - prev1;
        prev0 = sample.count[0];
        prev1 = sample.count[1];
        rev_milli = (sample.count[0] * 1000) / ENCTEST_COUNTS_PER_REV;

        kconsole_puts("$ENC,");
        kconsole_put_u32(time_ticks());
        kconsole_puts(",");
        print_i32(sample.count[0]);
        kconsole_puts(",");
        print_i32(delta0);
        kconsole_puts(",");
        print_i32(rev_milli);
        kconsole_puts(",");
        kconsole_put_u32(sample.error[0]);
        kconsole_puts(",");
        print_i32(sample.count[1]);
        kconsole_puts(",");
        print_i32(delta1);
        kconsole_puts(",");
        kconsole_put_u32(sample.error[1]);
        kconsole_puts("\n");
    }
}
