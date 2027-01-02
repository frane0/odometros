#include "imu.h"
#include "kconsole.h"
#include "mutex.h"
#include "quad.h"
#include "syscall.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

/**
 * @brief Return the length of a NUL-terminated string.
 *
 * @param s String to measure. Must not be NULL.
 * @return Number of bytes before the terminator.
 */
static uint32_t u_strlen(const char *s)
{
    uint32_t n = 0;

    while (s[n] != '\0') {
        n++;
    }
    return n;
}

/**
 * @brief Give up the CPU so another ready task can run.
 *
 * Issues SYS_YIELD.
 */
void task_yield(void)
{
    (void)syscall3(SYS_YIELD, 0, 0, 0);
}

/**
 * @brief Terminate the current task and switch away.
 *
 * Issues SYS_EXIT. Does not return. Also used as the return address of
 * every task.
 */
void task_exit(void)
{
    (void)syscall3(SYS_EXIT, 0, 0, 0);
    for (;;) {
    }
}

/**
 * @brief Sleep the current task for a number of kernel ticks.
 *
 * Thin wrapper around time_delay().
 *
 * @param ticks Number of ticks to wait. 0 yields.
 */
void task_delay(uint32_t ticks)
{
    time_delay(ticks);
}

/**
 * @brief Return the kernel tick count.
 *
 * Issues SYS_TICKS.
 *
 * @return Current software tick count.
 */
uint32_t time_ticks(void)
{
    return syscall3(SYS_TICKS, 0, 0, 0);
}

/**
 * @brief Block the current task for a number of ticks.
 *
 * Issues SYS_DELAY. A delay of 0 yields.
 *
 * @param ticks Number of kernel ticks to wait. 0 means yield.
 */
void time_delay(uint32_t ticks)
{
    (void)syscall3(SYS_DELAY, ticks, 0, 0);
}

/**
 * @brief Acquire a kernel mutex, blocking the current task if it is held.
 *
 * Issues SYS_MUTEX_LOCK.
 *
 * @param id Kernel mutex id such as MUTEX_DEMO.
 */
void mutex_lock(uint32_t id)
{
    (void)syscall3(SYS_MUTEX_LOCK, id, 0, 0);
}

/**
 * @brief Release a kernel mutex held by the current task.
 *
 * Issues SYS_MUTEX_UNLOCK.
 *
 * @param id Kernel mutex id such as MUTEX_DEMO.
 */
void mutex_unlock(uint32_t id)
{
    (void)syscall3(SYS_MUTEX_UNLOCK, id, 0, 0);
}

/**
 * @brief Write a NUL-terminated string through the console syscall.
 *
 * @param s String to print. Must not be NULL.
 */
void kconsole_puts(const char *s)
{
    uint32_t len = u_strlen(s);

    (void)syscall3(SYS_WRITE, len, (uint32_t)s, 0);
}

/**
 * @brief Write one character through the console syscall.
 *
 * @param c Character to send.
 */
void kconsole_putc(char c)
{
    char buf = c;

    (void)syscall3(SYS_WRITE, 1, (uint32_t)&buf, 0);
}

/**
 * @brief Print an unsigned 32-bit decimal value through the console syscall.
 *
 * @param value Number to print. Zero is printed as "0".
 */
void kconsole_put_u32(uint32_t value)
{
    char buf[10];
    int i = 0;

    if (value == 0) {
        kconsole_putc('0');
        return;
    }

    while (value > 0) {
        buf[i++] = (char)('0' + (value % 10u));
        value /= 10u;
    }
    while (i > 0) {
        kconsole_putc(buf[--i]);
    }
}

/**
 * @brief Copy the latest wheel counts and error counters.
 *
 * Issues SYS_QUAD_READ. The destination must lie on the caller stack.
 *
 * @param out Destination sample. Must not be NULL.
 */
void quad_read(struct quad_sample *out)
{
    (void)syscall3(SYS_QUAD_READ, (uint32_t)out, 0, 0);
}

/**
 * @brief Read gyro Z and accelerometer axes.
 *
 * Issues SYS_IMU_READ. The destination must lie on the caller stack.
 *
 * @param out Destination sample. Must not be NULL.
 * @return 0 on success, or -1 on timeout or protocol error.
 */
int imu_read(struct imu_sample *out)
{
    return (int)syscall3(SYS_IMU_READ, (uint32_t)out, 0, 0);
}

/**
 * @brief Read fused yaw, pitch, and roll.
 *
 * Issues SYS_IMU_READ_EULER. The destination must lie on the caller stack.
 *
 * @param out Destination sample. Must not be NULL.
 * @return 0 on success, or -1 on timeout or protocol error.
 */
int imu_read_euler(struct imu_euler *out)
{
    return (int)syscall3(SYS_IMU_READ_EULER, (uint32_t)out, 0, 0);
}
