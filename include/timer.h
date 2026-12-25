#ifndef ODOMETROS_TIMER_H
#define ODOMETROS_TIMER_H

#include <stdint.h>

void timer_init(void);
void timer_start_tick(void);
void timer_start_periodic(uint32_t interval_cycles);
void timer_irq(void);
uint32_t timer_ticks(void);

#endif
