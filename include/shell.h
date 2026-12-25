#ifndef ODOMETROS_SHELL_H
#define ODOMETROS_SHELL_H

/**
 * @brief M-mode UART shell task.
 *
 * Polls the console for input, echoes characters, starts demo tasks by
 * name, and treats Ctrl+C as an interrupt. Other tasks keep running
 * because the shell delays when the RX FIFO is empty.
 *
 * @param arg Unused.
 */
void shell_task(void *arg);

#endif
