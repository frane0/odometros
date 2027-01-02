#include "config.h"
#include "imutest.h"
#include "imu.h"
#include "kconsole.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

/** Telemetry period in kernel ticks. */
#define IMUTEST_PERIOD_TICKS 100u
/** BNO055 default Euler scale: 16 LSB per degree. */
#define IMUTEST_LSB_PER_DEG 16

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
 * @brief Convert a raw BNO055 Euler LSB value to millidegrees.
 *
 * @param raw Angle in sensor LSBs, 16 LSB per degree.
 * @return Angle in millidegrees.
 */
static int32_t raw_to_mdeg(int16_t raw)
{
    return ((int32_t)raw * 1000) / IMUTEST_LSB_PER_DEG;
}

/**
 * @brief Start the IMU bring-up task if it is not already running.
 *
 * @return Task id on success, -2 if already running, -3 if the task
 *         table is full, or -4 if odometry already owns the IMU.
 */
int imutest_start(void)
{
    if (task_find("imu") != 0) {
        return -2;
    }
    if (task_find("odom") != 0) {
        return -4;
    }
    (void)imu_init();
    return task_create("imu", imutest_task, 0, CONFIG_PRIO_NORMAL);
}

/**
 * @brief Stop the IMU bring-up task if it is running.
 *
 * @return 1 if a task was stopped, otherwise 0.
 */
int imutest_stop(void)
{
    struct tcb *task = task_find("imu");

    if (task == 0) {
        return 0;
    }
    return task_kill(task->id) == 0 ? 1 : 0;
}

/**
 * @brief IMU test task body.
 *
 * Initializes the IMU, then periodically reads fused yaw, pitch, and
 * roll and prints one telemetry line.
 *
 * Format: $IMU,tick,yaw_mdeg,pitch_mdeg,roll_mdeg,imu
 *
 * @param arg Unused.
 */
void imutest_task(void *arg)
{
    struct imu_euler euler;
    int imu_ok = 0;

    (void)arg;
    euler.yaw = 0;
    euler.pitch = 0;
    euler.roll = 0;
    euler.ok = 0;

    if (imu_read_euler(&euler) == 0) {
        imu_ok = 1;
        task_delay(100);
    }
    kconsole_puts(imu_ok ? "imu test ok\n" : "imu test missing\n");

    for (;;) {
        int32_t yaw_mdeg;
        int32_t pitch_mdeg;
        int32_t roll_mdeg;

        task_delay(IMUTEST_PERIOD_TICKS);
        imu_ok = 0;
        if (imu_read_euler(&euler) == 0) {
            imu_ok = 1;
        }
        yaw_mdeg = raw_to_mdeg(euler.yaw);
        pitch_mdeg = raw_to_mdeg(euler.pitch);
        roll_mdeg = raw_to_mdeg(euler.roll);

        kconsole_puts("$IMU,");
        kconsole_put_u32(time_ticks());
        kconsole_puts(",");
        print_i32(yaw_mdeg);
        kconsole_puts(",");
        print_i32(pitch_mdeg);
        kconsole_puts(",");
        print_i32(roll_mdeg);
        kconsole_puts(",");
        kconsole_put_u32((uint32_t)imu_ok);
        kconsole_puts("\n");
    }
}
