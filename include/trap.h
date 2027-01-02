#ifndef ODOMETROS_TRAP_H
#define ODOMETROS_TRAP_H

#include <stdint.h>

/** Byte size of the trap frame allocated by trap_entry. */
#define TRAP_FRAME_SIZE 144u

/**
 * Saved integer context stored on a task stack across a trap or first start.
 *
 * Layout matches trap_entry in arch/riscv/trap/trap.S. Offsets 120, 124,
 * and 128 hold mepc, mstatus, and the task stack pointer before the trap.
 * The structure is padded to TRAP_FRAME_SIZE bytes.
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
    uint32_t sp;
    uint32_t pad[3];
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
 * Timer interrupts increment the tick and run the scheduler. Environment
 * calls from U-mode or M-mode are treated as syscalls. Access faults and
 * illegal instructions from U-mode kill the faulting task. The same faults
 * from M-mode halt the hart.
 *
 * @param frame Saved register image for the interrupted context. mepc in
 *              this frame may be updated before trap_entry restores it.
 */
void trap_handler(struct trap_frame *frame);

/**
 * @brief Install the kernel IRQ stack used while traps are handled.
 *
 * Writes the top of the dedicated machine stack into mscratch. Must run
 * before the first interrupt or syscall.
 */
void trap_set_kernel_stack(void);

#endif
