#ifndef ODOMETROS_ODOMETRY_H
#define ODOMETROS_ODOMETRY_H

/**
 * @brief Start the odometry task if it is not already running.
 *
 * @return Task id on success, -2 if already running, or -3 if the task
 *         table is full.
 */
int odometry_start(void);

/**
 * @brief Stop the odometry task if it is running.
 *
 * @return 1 if a task was stopped, otherwise 0.
 */
int odometry_stop(void);

/**
 * @brief Odometry task body.
 *
 * Initializes sensors, calibrates gyro bias, then periodically reads
 * encoders and the IMU, updates the Q16.16 pose, and prints a telemetry
 * line.
 *
 * @param arg Unused.
 */
void odometry_task(void *arg);

#endif
