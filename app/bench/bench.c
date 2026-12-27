#include "bench.h"
#include "config.h"
#include "csr.h"
#include "kconsole.h"
#include "task.h"
#include "timer.h"

#include <stdint.h>

#define BENCH_IRQ_MAX     CONFIG_BENCH_IRQ_SAMPLES
#define BENCH_SWITCH_MAX  CONFIG_BENCH_SWITCH_SAMPLES
#define BENCH_JITTER_MAX  CONFIG_BENCH_JITTER_SAMPLES

/* One buffer is reused because irq, switch, and jitter run sequentially. */
static uint32_t bench_samples[CONFIG_BENCH_SAMPLE_MAX];

static volatile uint32_t irq_count;
static volatile uint32_t irq_armed;
static volatile uint32_t switch_count;
static volatile uint32_t switch_t0;
static volatile uint32_t jitter_count;
static volatile uint32_t jitter_misses;
static volatile uint32_t bench_done;
static volatile int bench_active;

/**
 * @brief Sort an array of unsigned samples in place.
 *
 * Insertion sort is sufficient for the campaign sample counts.
 *
 * @param values Sample buffer. Must not be NULL when n is non-zero.
 * @param n Number of samples.
 */
static void sort_u32(uint32_t *values, uint32_t n)
{
    uint32_t i;

    for (i = 1; i < n; i++) {
        uint32_t key = values[i];
        uint32_t j = i;

        while (j > 0 && values[j - 1u] > key) {
            values[j] = values[j - 1u];
            j--;
        }
        values[j] = key;
    }
}

/**
 * @brief Return the sample at a percentile of a sorted array.
 *
 * @param sorted Ascending samples. Must not be NULL when n is non-zero.
 * @param n Number of samples. Must be non-zero.
 * @param pct Percentile in 0..100.
 * @return Sample at that percentile.
 */
static uint32_t percentile_u32(const uint32_t *sorted, uint32_t n, uint32_t pct)
{
    uint32_t idx;

    if (n == 1u) {
        return sorted[0];
    }
    idx = ((n - 1u) * pct) / 100u;
    return sorted[idx];
}

/**
 * @brief Print min, median, p95, max, and mean for one sample set.
 *
 * The input buffer is sorted in place.
 *
 * @param kind Token written after $BENCH, for example "irq".
 * @param values Sample buffer. Must not be NULL.
 * @param n Number of valid samples.
 */
static void print_stats(const char *kind, uint32_t *values, uint32_t n)
{
    uint32_t i;
    uint32_t sum = 0;
    uint32_t mean = 0;

    kconsole_puts("$BENCH,");
    kconsole_puts(kind);
    kconsole_puts(",n=");
    kconsole_put_u32(n);

    if (n == 0) {
        kconsole_puts(",empty\n");
        return;
    }

    sort_u32(values, n);
    for (i = 0; i < n; i++) {
        sum += values[i];
    }
    mean = sum / n;

    kconsole_puts(",min=");
    kconsole_put_u32(values[0]);
    kconsole_puts(",med=");
    kconsole_put_u32(percentile_u32(values, n, 50u));
    kconsole_puts(",p95=");
    kconsole_put_u32(percentile_u32(values, n, 95u));
    kconsole_puts(",max=");
    kconsole_put_u32(values[n - 1u]);
    kconsole_puts(",mean=");
    kconsole_put_u32(mean);
    kconsole_puts("\n");
}

/**
 * @brief Convert a cycle delta to microseconds at the platform timebase.
 *
 * FPGA platforms clock mtime once per core cycle, so cycles convert
 * directly. Integer microseconds truncate toward zero.
 *
 * @param cycles Timer or core cycles.
 * @param hz Timebase in Hz. Must not be zero.
 * @return Whole microseconds.
 */
static uint32_t cycles_to_us(uint32_t cycles, uint32_t hz)
{
    return (uint32_t)(((uint64_t)cycles * 1000000ull) / (uint64_t)hz);
}

/**
 * @brief Print the microsecond view of a cycle statistic line.
 *
 * @param kind Token written after $BENCHUS.
 * @param med_cycles Median in cycles.
 * @param p95_cycles 95th percentile in cycles.
 * @param max_cycles Maximum in cycles.
 */
static void print_us(const char *kind, uint32_t med_cycles, uint32_t p95_cycles,
                     uint32_t max_cycles)
{
    uint32_t hz = timer_interval_cycles() * CONFIG_TICK_HZ;

    if (hz == 0) {
        return;
    }
    kconsole_puts("$BENCHUS,");
    kconsole_puts(kind);
    kconsole_puts(",med_us=");
    kconsole_put_u32(cycles_to_us(med_cycles, hz));
    kconsole_puts(",p95_us=");
    kconsole_put_u32(cycles_to_us(p95_cycles, hz));
    kconsole_puts(",max_us=");
    kconsole_put_u32(cycles_to_us(max_cycles, hz));
    kconsole_puts("\n");
}

/**
 * @brief Wait until bench_done is set or the run is cancelled.
 */
static void wait_done(void)
{
    while (!bench_done && bench_active) {
        task_delay(1);
    }
}

/**
 * @brief First ping-pong task for the context-switch measurement.
 *
 * Records the cycle counter and yields so the peer can close the interval.
 *
 * @param arg Unused.
 */
static void switch_task_a(void *arg)
{
    (void)arg;
    while (bench_active && switch_count < BENCH_SWITCH_MAX) {
        switch_t0 = csr_read_cycle();
        task_yield();
    }
    bench_done = 1;
}

/**
 * @brief Second ping-pong task for the context-switch measurement.
 *
 * Completes each yield interval started by switch_task_a.
 *
 * @param arg Unused.
 */
static void switch_task_b(void *arg)
{
    (void)arg;
    while (bench_active && switch_count < BENCH_SWITCH_MAX) {
        uint32_t now = csr_read_cycle();
        uint32_t n = switch_count;

        if (n < BENCH_SWITCH_MAX) {
            bench_samples[n] = now - switch_t0;
            switch_count = n + 1u;
        }
        task_yield();
    }
    bench_done = 1;
}

/**
 * @brief Periodic task that records wake-time jitter and deadline misses.
 *
 * The expected instant advances by the nominal period in cycles so a late
 * wake is visible as positive jitter.
 *
 * @param arg Unused.
 */
static void jitter_task(void *arg)
{
    uint32_t period_cycles;
    uint32_t expected;
    uint32_t i;

    (void)arg;
    period_cycles = timer_interval_cycles() * CONFIG_BENCH_JITTER_PERIOD;
    task_delay(CONFIG_BENCH_JITTER_PERIOD);
    expected = csr_read_cycle() + period_cycles;

    for (i = 0; i < BENCH_JITTER_MAX && bench_active; i++) {
        uint32_t now;
        int32_t delta;
        uint32_t abs_delta;

        task_delay(CONFIG_BENCH_JITTER_PERIOD);
        now = csr_read_cycle();
        delta = (int32_t)(now - expected);
        abs_delta = (delta < 0) ? (uint32_t)(-delta) : (uint32_t)delta;
        bench_samples[i] = abs_delta;
        if (delta > (int32_t)period_cycles) {
            jitter_misses++;
        }
        jitter_count = i + 1u;
        expected += period_cycles;
    }
    bench_done = 1;
}

/**
 * @brief Collect timer-interrupt latency samples.
 *
 * Arms the ISR hook and waits until CONFIG_BENCH_IRQ_SAMPLES values have
 * been stored, then prints cycle and microsecond summaries.
 */
static void run_irq(void)
{
    uint32_t n;
    uint32_t med;
    uint32_t p95;
    uint32_t maxv;

    irq_count = 0;
    irq_armed = 1;
    while (bench_active && irq_count < BENCH_IRQ_MAX) {
        task_delay(1);
    }
    irq_armed = 0;
    n = irq_count;
    print_stats("irq", bench_samples, n);
    if (n != 0) {
        sort_u32(bench_samples, n);
        med = percentile_u32(bench_samples, n, 50u);
        p95 = percentile_u32(bench_samples, n, 95u);
        maxv = bench_samples[n - 1u];
        print_us("irq", med, p95, maxv);
    }
}

/**
 * @brief Run the yield ping-pong context-switch measurement.
 *
 * Creates two high-priority tasks, waits for the sample buffer to fill,
 * then kills any leftover peer.
 */
static void run_switch(void)
{
    int id_a;
    int id_b;
    uint32_t n;
    uint32_t med;
    uint32_t p95;
    uint32_t maxv;

    switch_count = 0;
    bench_done = 0;
    id_a = task_create("bsw_a", switch_task_a, 0, CONFIG_PRIO_HIGH);
    id_b = task_create("bsw_b", switch_task_b, 0, CONFIG_PRIO_HIGH);
    if (id_a < 0 || id_b < 0) {
        kconsole_puts("bench switch: task table full\n");
        if (id_a >= 0) {
            task_kill((uint8_t)id_a);
        }
        if (id_b >= 0) {
            task_kill((uint8_t)id_b);
        }
        return;
    }
    wait_done();
    if (task_find("bsw_a") != 0) {
        task_kill(task_find("bsw_a")->id);
    }
    if (task_find("bsw_b") != 0) {
        task_kill(task_find("bsw_b")->id);
    }
    n = switch_count;
    print_stats("switch", bench_samples, n);
    if (n != 0) {
        sort_u32(bench_samples, n);
        med = percentile_u32(bench_samples, n, 50u);
        p95 = percentile_u32(bench_samples, n, 95u);
        maxv = bench_samples[n - 1u];
        print_us("switch", med, p95, maxv);
    }
}

/**
 * @brief Run the periodic jitter and deadline-miss measurement.
 *
 * Uses CONFIG_BENCH_JITTER_PERIOD ticks, matching the odometry period.
 */
static void run_jitter(void)
{
    int id;
    uint32_t n;
    uint32_t peak;
    uint32_t period_cycles;
    uint32_t i;

    jitter_count = 0;
    jitter_misses = 0;
    bench_done = 0;
    id = task_create("bjit", jitter_task, 0, CONFIG_PRIO_HIGH);
    if (id < 0) {
        kconsole_puts("bench jitter: task table full\n");
        return;
    }
    wait_done();
    if (task_find("bjit") != 0) {
        task_kill(task_find("bjit")->id);
    }

    n = jitter_count;
    print_stats("jitter", bench_samples, n);
    peak = 0;
    for (i = 0; i < n; i++) {
        if (bench_samples[i] > peak) {
            peak = bench_samples[i];
        }
    }
    period_cycles = timer_interval_cycles() * CONFIG_BENCH_JITTER_PERIOD;
    kconsole_puts("$BENCH,deadline,miss=");
    kconsole_put_u32(jitter_misses);
    kconsole_puts(",n=");
    kconsole_put_u32(n);
    kconsole_puts(",peak_cycles=");
    kconsole_put_u32(peak);
    kconsole_puts(",period_cycles=");
    kconsole_put_u32(period_cycles);
    kconsole_puts(",peak_ppm=");
    if (period_cycles != 0) {
        kconsole_put_u32((uint32_t)(((uint64_t)peak * 1000000ull) /
                                    (uint64_t)period_cycles));
    } else {
        kconsole_put_u32(0);
    }
    kconsole_puts("\n");
}

void bench_init(void)
{
    irq_count = 0;
    irq_armed = 0;
    switch_count = 0;
    jitter_count = 0;
    jitter_misses = 0;
    bench_done = 0;
    bench_active = 0;
}

void bench_on_timer(uint32_t entry_time, uint64_t deadline)
{
    uint32_t n;

    if (!irq_armed) {
        return;
    }
    n = irq_count;
    if (n >= BENCH_IRQ_MAX) {
        irq_armed = 0;
        return;
    }
    bench_samples[n] = entry_time - (uint32_t)deadline;
    irq_count = n + 1u;
}

int bench_run(const char *name)
{
    int run_irq_f = 0;
    int run_switch_f = 0;
    int run_jitter_f = 0;

    if (bench_active) {
        return -1;
    }
    if (name[0] == 'i' && name[1] == 'r' && name[2] == 'q' && name[3] == '\0') {
        run_irq_f = 1;
    } else if (name[0] == 's' && name[1] == 'w' && name[2] == 'i' &&
               name[3] == 't' && name[4] == 'c' && name[5] == 'h' &&
               name[6] == '\0') {
        run_switch_f = 1;
    } else if (name[0] == 'j' && name[1] == 'i' && name[2] == 't' &&
               name[3] == 't' && name[4] == 'e' && name[5] == 'r' &&
               name[6] == '\0') {
        run_jitter_f = 1;
    } else if (name[0] == 'a' && name[1] == 'l' && name[2] == 'l' &&
               name[3] == '\0') {
        run_irq_f = 1;
        run_switch_f = 1;
        run_jitter_f = 1;
    } else {
        return -1;
    }

    bench_active = 1;
    kconsole_puts("bench start\n");
    if (run_irq_f) {
        run_irq();
    }
    if (run_switch_f && bench_active) {
        run_switch();
    }
    if (run_jitter_f && bench_active) {
        run_jitter();
    }
    bench_active = 0;
    irq_armed = 0;
    kconsole_puts("bench done\n");
    return 0;
}

int bench_stop(void)
{
    int killed = 0;
    struct tcb *task;

    irq_armed = 0;
    bench_active = 0;
    bench_done = 1;

    task = task_find("bsw_a");
    if (task != 0 && task_kill(task->id) == 0) {
        killed++;
    }
    task = task_find("bsw_b");
    if (task != 0 && task_kill(task->id) == 0) {
        killed++;
    }
    task = task_find("bjit");
    if (task != 0 && task_kill(task->id) == 0) {
        killed++;
    }
    return killed;
}

int bench_busy(void)
{
    return bench_active;
}
