#ifndef ODOMETROS_ODOMETRY_H
#define ODOMETROS_ODOMETRY_H

/**
 * @brief Start the odometry task if it is not already running.
 *
 * @return Task id on success, -2 if already running, -3 if the task
 *         table is full, or -4 if the IMU test task already owns the IMU.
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
 * Initializes sensors, then periodically reads encoders and the IMU,
 * updates the Q16.16 pose, and prints a telemetry line.
 *
 * @param arg Unused.
 */
void odometry_task(void *arg);

#endif
