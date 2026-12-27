#ifndef ODOMETROS_CONFIG_H
#define ODOMETROS_CONFIG_H

#define CONFIG_BANNER "phase5"

/* Change only this value to retune the tick. Platforms convert Hz to cycles. */
#define CONFIG_TICK_HZ 1000u

#define CONFIG_MAX_TASKS 8u
#define CONFIG_TASK_STACK_SIZE 960u

#define CONFIG_PRIO_IDLE 0u
#define CONFIG_PRIO_LOW 1u
#define CONFIG_PRIO_NORMAL 2u
#define CONFIG_PRIO_HIGH 3u

/*
 * TODO(geometry): measure the chassis and update these placeholders.
 * Keep CONFIG_COUNTS_PER_REV at 1440 until the wheel radius, track width,
 * and encoder counts per revolution are verified on the real robot.
 * app/enctest still uses 1920 for the Pololu 30:1 x4 bring-up printout;
 * do not copy that value here until the geometry check is done.
 */
#define CONFIG_WHEEL_RADIUS_Q16 2097   /* 0.032 m */
#define CONFIG_TRACK_WIDTH_Q16  7864   /* 0.120 m */
#define CONFIG_COUNTS_PER_REV   1440
#define CONFIG_FUSION_ALPHA_Q16 45875  /* 0.70 */
#define CONFIG_ODOM_PERIOD_TICKS 20u
/** Stationary gyro samples averaged into bg,z before the pose loop. */
#define CONFIG_ODOM_CALIB_SAMPLES 50u

/* BNO055 transport on the custom core. Rebuild after changing this. */
#define CONFIG_IMU_BUS_UART 0
#define CONFIG_IMU_BUS_I2C  1
#define CONFIG_IMU_BUS      CONFIG_IMU_BUS_I2C

/*
 * 0 skips imu_init() so a missing or I2C-stuck BNO055 cannot stall odom.
 * Encoder yaw is used alone. Set to 1 only after the IMU path is proven.
 */
#define CONFIG_IMU_ENABLE 0

/* Experiment campaign sample counts. Jitter uses the 20-tick odometry period. */
#define CONFIG_BENCH_IRQ_SAMPLES     1000u
#define CONFIG_BENCH_SWITCH_SAMPLES  1000u
#define CONFIG_BENCH_JITTER_SAMPLES  1000u
#define CONFIG_BENCH_JITTER_PERIOD   20u
#define CONFIG_BENCH_SAMPLE_MAX      1000u

#endif
