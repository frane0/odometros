#include "config.h"
#include "fixed.h"
#include "imu.h"
#include "irq.h"
#include "kconsole.h"
#include "odometry.h"
#include "quad.h"
#include "task.h"
#include "time.h"

#include <stdint.h>

static q16_t pose_x;
static q16_t pose_y;
static q16_t pose_theta;
static int32_t prev_count[2];
static int imu_ok;
static uint32_t enc_err;
static uint32_t drop_count;
static uint32_t ovf_count;
static uint32_t calib_warn;
static int32_t gyro_bias;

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
 * @brief Return 1 if value does not fit in a signed 32-bit Q16.16 word.
 *
 * @param value Wide intermediate result.
 * @return 1 on overflow, otherwise 0.
 */
static int q16_overflows(int64_t value)
{
    return value > 2147483647LL || value < -2147483647LL - 1LL;
}

/**
 * @brief Multiply two Q16.16 values and count a saturating overflow.
 *
 * Uses the same shift as q16_mul. Does not change lib/fixed.
 *
 * @param a Left operand.
 * @param b Right operand.
 * @return Product in Q16.16, truncated toward zero on overflow.
 */
static q16_t odom_mul(q16_t a, q16_t b)
{
    int64_t wide = ((int64_t)a * (int64_t)b) >> 16;

    if (q16_overflows(wide)) {
        ovf_count++;
    }
    return (q16_t)wide;
}

/**
 * @brief Divide two Q16.16 values and count a saturating overflow.
 *
 * @param a Dividend.
 * @param b Divisor. Must not be zero.
 * @return Quotient in Q16.16, truncated toward zero on overflow.
 */
static q16_t odom_div(q16_t a, q16_t b)
{
    int64_t wide = ((int64_t)a << 16) / (int64_t)b;

    if (q16_overflows(wide)) {
        ovf_count++;
    }
    return (q16_t)wide;
}

/**
 * @brief Convert a signed integer to Q16.16 and count overflow.
 *
 * @param value Integer value.
 * @return value << 16, or a truncated word if the shift overflows.
 */
static q16_t odom_from_int(int32_t value)
{
    int64_t wide = (int64_t)value << 16;

    if (q16_overflows(wide)) {
        ovf_count++;
    }
    return (q16_t)wide;
}

/**
 * @brief Add two Q16.16 values and count overflow.
 *
 * @param a Left operand.
 * @param b Right operand.
 * @return Sum in Q16.16.
 */
static q16_t odom_add(q16_t a, q16_t b)
{
    int64_t wide = (int64_t)a + (int64_t)b;

    if (q16_overflows(wide)) {
        ovf_count++;
    }
    return (q16_t)wide;
}

/**
 * @brief Convert a raw BNO055 gyro Z sample to Q16.16 rad/s.
 *
 * Default scale is 16 LSB per degree/s. Bias is subtracted in LSB.
 *
 * @param raw Raw gyro Z.
 * @return Yaw rate in Q16.16 rad/s.
 */
static q16_t gyro_raw_to_rads(int32_t raw)
{
    q16_t deg = odom_div(odom_from_int(raw), q16_from_int(16));

    return odom_mul(deg, 1144); /* pi/180 ≈ 0.01745 */
}

/**
 * @brief Print one telemetry line for the current pose.
 *
 * Format: $ODO,tick,x_mm,y_mm,theta_mrad,v_mm_s,omega_mrad_s,imu,enc_err,drop,ovf,calib_warn
 *
 * @param v Forward speed in Q16.16 m/s.
 * @param omega Yaw rate in Q16.16 rad/s.
 */
static void odometry_publish(q16_t v, q16_t omega)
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
    kconsole_puts(",");
    kconsole_put_u32(enc_err);
    kconsole_puts(",");
    kconsole_put_u32(drop_count);
    kconsole_puts(",");
    kconsole_put_u32(ovf_count);
    kconsole_puts(",");
    kconsole_put_u32(calib_warn);
    kconsole_puts("\n");
}

/**
 * @brief Average stationary gyro Z samples into gyro_bias.
 *
 * Encoder motion during the window sets calib_warn. A failed IMU read
 * increments drop_count and leaves the remaining samples unused.
 *
 * @param quad Scratch sample for encoder motion checks.
 * @param imu Scratch sample for gyro reads.
 */
static void odometry_calibrate(struct quad_sample *quad, struct imu_sample *imu)
{
    uint32_t i;
    int32_t sum = 0;
    uint32_t got = 0;
    int32_t start0;
    int32_t start1;

    gyro_bias = 0;
    calib_warn = 0;
    if (!imu_ok) {
        return;
    }

    quad_read(quad);
    start0 = quad->count[0];
    start1 = quad->count[1];

    for (i = 0; i < CONFIG_ODOM_CALIB_SAMPLES; i++) {
        task_delay(CONFIG_ODOM_PERIOD_TICKS);
        if (imu_read(imu) != 0) {
            drop_count++;
            imu_ok = 0;
            break;
        }
        sum += imu->gyro_z;
        got++;
        quad_read(quad);
        if (quad->count[0] != start0 || quad->count[1] != start1) {
            calib_warn = 1;
        }
        enc_err = quad->error[0] + quad->error[1];
    }

    if (got != 0) {
        gyro_bias = sum / (int32_t)got;
    }
}

/**
 * @brief Start the odometry task if it is not already running.
 *
 * @return Task id on success, -2 if already running, or -3 if the task
 *         table is full.
 */
int odometry_start(void)
{
    if (task_find("odom") != 0) {
        return -2;
    }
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
 * Initializes sensors, calibrates gyro bias while the robot is still,
 * then periodically reads encoders and the IMU, updates the Q16.16 pose,
 * and prints a telemetry line.
 *
 * @param arg Unused.
 */
void odometry_task(void *arg)
{
    struct quad_sample quad;
    struct imu_sample imu;
    q16_t radius = CONFIG_WHEEL_RADIUS_Q16;
    q16_t track = CONFIG_TRACK_WIDTH_Q16;
    q16_t cpr = q16_from_int(CONFIG_COUNTS_PER_REV);
    q16_t two_pi = 411775;
    q16_t alpha = CONFIG_FUSION_ALPHA_Q16;
    q16_t dt = q16_div(q16_from_int(CONFIG_ODOM_PERIOD_TICKS),
                       q16_from_int((int32_t)CONFIG_TICK_HZ));
    q16_t prev_omega_z = 0;
    int have_prev_omega = 0;

    (void)arg;
    pose_x = 0;
    pose_y = 0;
    pose_theta = 0;
    imu_ok = 0;
    enc_err = 0;
    drop_count = 0;
    ovf_count = 0;
    calib_warn = 0;
    gyro_bias = 0;

    quad_init();
    quad_enable_irq();
    irq_enable_cpu();
#if CONFIG_IMU_ENABLE
    if (imu_init() == 0) {
        imu_ok = 1;
    }
#else
    imu_ok = 0;
#endif

    kconsole_puts(imu_ok ? "odom imu ok\n" : "odom imu missing\n");
    odometry_calibrate(&quad, &imu);
    kconsole_puts(calib_warn ? "odom calib moved\n" : "odom calib ok\n");

    quad_read(&quad);
    prev_count[0] = quad.count[0];
    prev_count[1] = quad.count[1];
    enc_err = quad.error[0] + quad.error[1];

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
        q16_t omega_z;

        task_delay(CONFIG_ODOM_PERIOD_TICKS);
        quad_read(&quad);
        dnl = quad.count[0] - prev_count[0];
        dnr = quad.count[1] - prev_count[1];
        prev_count[0] = quad.count[0];
        prev_count[1] = quad.count[1];
        enc_err = quad.error[0] + quad.error[1];

        kconsole_puts("$RAW,");
        print_i32(dnl);
        kconsole_puts(",");
        print_i32(dnr);
        kconsole_puts(",0\n");

        dsl = odom_mul(odom_div(odom_from_int(dnl), cpr), odom_mul(two_pi, radius));
        dsr = odom_mul(odom_div(odom_from_int(dnr), cpr), odom_mul(two_pi, radius));
        ds = odom_div(odom_add(dsl, dsr), q16_from_int(2));
        dtheta_enc = odom_div(dsr - dsl, track);

        dtheta_imu = 0;
        if (imu_ok && imu_read(&imu) == 0) {
            omega_z = gyro_raw_to_rads((int32_t)imu.gyro_z - gyro_bias);
            if (have_prev_omega) {
                dtheta_imu = odom_mul(odom_div(odom_add(omega_z, prev_omega_z),
                                               q16_from_int(2)),
                                      dt);
            } else {
                dtheta_imu = odom_mul(omega_z, dt);
            }
            prev_omega_z = omega_z;
            have_prev_omega = 1;
        } else if (imu_ok) {
            drop_count++;
            imu_ok = 0;
        }

        if (imu_ok) {
            dtheta = odom_add(odom_mul(alpha, dtheta_imu),
                              odom_mul(Q16_ONE - alpha, dtheta_enc));
        } else {
            dtheta = dtheta_enc;
        }

        mid = odom_add(pose_theta, odom_div(dtheta, q16_from_int(2)));
        pose_x = odom_add(pose_x, odom_mul(ds, q16_cos(mid)));
        pose_y = odom_add(pose_y, odom_mul(ds, q16_sin(mid)));
        pose_theta = q16_wrap_pi(odom_add(pose_theta, dtheta));
        v = odom_div(ds, dt);
        omega = odom_div(dtheta, dt);
        odometry_publish(v, omega);
    }
}
