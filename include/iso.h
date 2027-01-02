#ifndef ODOMETROS_ISO_H
#define ODOMETROS_ISO_H

/**
 * @brief Run the H1 isolation matrix from the machine-mode shell.
 *
 * Starts one authorized U-mode task and several faulting U-mode tasks,
 * waits for each to finish or be killed, and prints PASS or FAIL lines.
 */
void iso_run(void);

#endif
