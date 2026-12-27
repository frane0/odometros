#ifndef ODOMETROS_TRAP_H
#define ODOMETROS_TRAP_H

#include <stdint.h>

/**
 * Saved integer context stored on a task stack across a trap or first start.
 *
 * Layout matches trap_entry in arch/riscv/trap/trap.S. Offsets 120 and 124
 * hold mepc and mstatus.
 */
struct trap_frame {
    uint32_t ra;
    uint32_t gp;
    uint32_t tp;
    uint32_t t0;
    uint32_t t1;
    uint32_t t2;
    uint32_t s0;
    uint32_t s1;
    uint32_t a0;
    uint32_t a1;
    uint32_t a2;
    uint32_t a3;
    uint32_t a4;
    uint32_t a5;
    uint32_t a6;
    uint32_t a7;
    uint32_t s2;
    uint32_t s3;
    uint32_t s4;
    uint32_t s5;
    uint32_t s6;
    uint32_t s7;
    uint32_t s8;
    uint32_t s9;
    uint32_t s10;
    uint32_t s11;
    uint32_t t3;
    uint32_t t4;
    uint32_t t5;
    uint32_t t6;
    uint32_t mepc;
    uint32_t mstatus;
};

/**
 * @brief Point mtvec at the assembly trap entry.
 *
 * Must run in machine mode before interrupts are enabled. trap_entry saves
 * a full trap_frame, calls trap_handler(), then restores and returns with
 * mret.
 */
void trap_init(void);

/**
 * @brief Dispatch the current machine trap or interrupt.
 *
 * Timer interrupts increment the tick and run the scheduler. Machine
 * software and external interrupts are ignored. Illegal instructions are
 * logged and skipped. Environment calls from M-mode advance mepc by 4 so
 * yield, delay, exit, and mutex waits can resume. Any other cause is
 * logged and the hart spins.
 *
 * @param frame Saved register image for the interrupted context. mepc in
 *              this frame may be updated before trap_entry restores it.
 */
void trap_handler(struct trap_frame *frame);

/**
 * Low half of the time CSR sampled at the start of trap_entry.
 *
 * Written from assembly before the rest of the trap frame is saved.
 */
extern volatile uint32_t trap_time_sample;

#endif
