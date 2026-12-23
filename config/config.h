#ifndef ODOMETROS_CONFIG_H
#define ODOMETROS_CONFIG_H

/* Phase 1 bring-up interval: 1 second on QEMU virt (10 MHz timebase).
 * The RTOS tick period is a Phase 2 decision gate.
 */
#define CONFIG_BANNER "phase1"
#define CONFIG_PHASE1_TICK_CYCLES 10000000u

#endif
