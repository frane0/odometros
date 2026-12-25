#ifndef ODOMETROS_CONFIG_H
#define ODOMETROS_CONFIG_H

#define CONFIG_BANNER "phase3"

/* Change only this value to retune the tick. Platforms convert Hz to cycles. */
#define CONFIG_TICK_HZ 1000u

#define CONFIG_MAX_TASKS 8u
#define CONFIG_TASK_STACK_SIZE 1024u

#define CONFIG_PRIO_IDLE 0u
#define CONFIG_PRIO_LOW 1u
#define CONFIG_PRIO_NORMAL 2u
#define CONFIG_PRIO_HIGH 3u

#endif
