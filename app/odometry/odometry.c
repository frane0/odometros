#include "config.h"
#include "fixed.h"
#include "imu.h"
#include "kconsole.h"
#include "odometry.h"
#include "quad.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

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
 * @brief Convert a Q16.16 metre value to millimetres.
 *
 * @param metres Distance in metres, Q16.16.
 * @return Distance in millimetres.
 */
static int32_t q16_to_mm(q16_t metres)
{
    return q16_to_int(q16_mul(metres, q16_from_int(1000)));
}

/**
 * @brief Convert a Q16.16 radian value to milliradians.
 *
 * @param radians Angle in radians, Q16.16.
 * @return Angle in milliradians.
 */
static int32_t q16_to_mrad(q16_t radians)
{
    return q16_to_int(q16_mul(radians, q16_from_int(1000)));
}

/**
 * @brief Print one telemetry line for the current pose.
 *
 * Format: $ODO,tick,x_mm,y_mm,theta_mrad,v_mm_s,omega_mrad_s,imu
 *
 * @param pose_x Current X position in Q16.16 metres.
 * @param pose_y Current Y position in Q16.16 metres.
 * @param pose_theta Current heading in Q16.16 radians.
 * @param v Forward speed in Q16.16 m/s.
 * @param omega Yaw rate in Q16.16 rad/s.
 * @param imu_ok Non-zero if the last IMU sample was valid.
 */
static void odometry_publish(q16_t pose_x, q16_t pose_y, q16_t pose_theta,
                             q16_t v, q16_t omega, int imu_ok)
{
    kconsole_puts("$ODO,");
    kconsole_put_u32(time_ticks());
    kconsole_puts(",");
    print_i32(q16_to_mm(pose_x));
    kconsole_puts(",");
    print_i32(q16_to_mm(pose_y));
    kconsole_puts(",");
    print_i32(q16_to_mrad(pose_theta));
    kconsole_puts(",");
    print_i32(q16_to_mm(v));
    kconsole_puts(",");
    print_i32(q16_to_mrad(omega));
    kconsole_puts(",");
    kconsole_put_u32((uint32_t)imu_ok);
    kconsole_puts("\n");
}

/**
 * @brief Start the odometry task if it is not already running.
 *
 * Initializes the IMU in machine mode before the U-mode task starts.
 *
 * @return Task id on success, -2 if already running, -3 if the task
 *         table is full, or -4 if the IMU test task already owns the IMU.
 */
int odometry_start(void)
{
    if (task_find("odom") != 0) {
        return -2;
    }
    if (task_find("imu") != 0) {
        return -4;
    }
    (void)imu_init();
    return task_create("odom", odometry_task, 0, CONFIG_PRIO_NORMAL);
}

/**
 * @brief Stop the odometry task if it is running.
 *
 * @return 1 if a task was stopped, otherwise 0.
 */
int odometry_stop(void)
{
    struct tcb *task = task_find("odom");

    if (task == 0) {
        return 0;
    }
    return task_kill(task->id) == 0 ? 1 : 0;
}

/**
 * @brief Odometry task body.
 *
 * Periodically reads encoders and the IMU, updates the Q16.16 pose, and
 * prints a telemetry line. Sensor drivers stay in the kernel; this task
 * only uses syscalls.
 *
 * @param arg Unused.
 */
void odometry_task(void *arg)
{
    struct quad_sample quad;
    struct imu_sample imu;
    q16_t pose_x = 0;
    q16_t pose_y = 0;
    q16_t pose_theta = 0;
    q16_t radius = CONFIG_WHEEL_RADIUS_Q16;
    q16_t track = CONFIG_TRACK_WIDTH_Q16;
    q16_t cpr = q16_from_int(CONFIG_COUNTS_PER_REV);
    q16_t two_pi = 411775;
    q16_t alpha = CONFIG_FUSION_ALPHA_Q16;
    q16_t dt = q16_div(q16_from_int(CONFIG_ODOM_PERIOD_TICKS),
                       q16_from_int((int32_t)CONFIG_TICK_HZ));
    int32_t prev_count[2];
    int imu_ok = 0;
    int imu_present = 0;

    (void)arg;

    quad_read(&quad);
    prev_count[0] = quad.count[0];
    prev_count[1] = quad.count[1];
    if (imu_read(&imu) == 0) {
        imu_present = 1;
        imu_ok = 1;
    }
    kconsole_puts(imu_ok ? "odom imu ok\n" : "odom imu missing\n");

    for (;;) {
        int32_t dnl;
        int32_t dnr;
        q16_t dsl;
        q16_t dsr;
        q16_t ds;
        q16_t dtheta_enc;
        q16_t dtheta_imu;
        q16_t dtheta;
        q16_t mid;
        q16_t v;
        q16_t omega;

        task_delay(CONFIG_ODOM_PERIOD_TICKS);
        quad_read(&quad);
        dnl = quad.count[0] - prev_count[0];
        dnr = quad.count[1] - prev_count[1];
        prev_count[0] = quad.count[0];
        prev_count[1] = quad.count[1];

        dsl = q16_mul(q16_div(q16_from_int(dnl), cpr), q16_mul(two_pi, radius));
        dsr = q16_mul(q16_div(q16_from_int(dnr), cpr), q16_mul(two_pi, radius));
        ds = q16_div(dsl + dsr, q16_from_int(2));
        dtheta_enc = q16_div(dsr - dsl, track);

        dtheta_imu = 0;
        imu_ok = 0;
        if (imu_present && imu_read(&imu) == 0) {
            /* BNO055 gyro default: 16 LSB per degree/s. */
            q16_t deg = q16_div(q16_from_int(imu.gyro_z), q16_from_int(16));
            q16_t omega_z = q16_mul(deg, 1144); /* pi/180 ≈ 0.01745 */
            dtheta_imu = q16_mul(omega_z, dt);
            imu_ok = 1;
        }

        if (imu_ok) {
            dtheta = q16_mul(alpha, dtheta_imu) +
                     q16_mul(Q16_ONE - alpha, dtheta_enc);
        } else {
            dtheta = dtheta_enc;
        }

        mid = pose_theta + q16_div(dtheta, q16_from_int(2));
        pose_x += q16_mul(ds, q16_cos(mid));
        pose_y += q16_mul(ds, q16_sin(mid));
        pose_theta = q16_wrap_pi(pose_theta + dtheta);
        v = q16_div(ds, dt);
        omega = q16_div(dtheta, dt);
        odometry_publish(pose_x, pose_y, pose_theta, v, omega, imu_ok);
    }
}
