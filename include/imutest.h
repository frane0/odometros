#ifndef ODOMETROS_IMUTEST_H
#define ODOMETROS_IMUTEST_H

/**
 * @brief Start the IMU bring-up task if it is not already running.
 *
 * @return Task id on success, -2 if already running, -3 if the task
 *         table is full, or -4 if odometry already owns the IMU.
 */
int imutest_start(void);

/**
 * @brief Stop the IMU bring-up task if it is running.
 *
 * @return 1 if a task was stopped, otherwise 0.
 */
int imutest_stop(void);

/**
 * @brief IMU test task body.
 *
 * Initializes the IMU, then periodically reads fused yaw, pitch, and
 * roll and prints one telemetry line.
 *
 * @param arg Unused.
 */
void imutest_task(void *arg);

#endif
