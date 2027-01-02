#ifndef ODOMETROS_SYSCALL_H
#define ODOMETROS_SYSCALL_H

#include <stdint.h>

/** Yield the CPU to another ready task. */
#define SYS_YIELD          1u
/** Sleep for the tick count in a0. */
#define SYS_DELAY          2u
/** Terminate the calling task. */
#define SYS_EXIT           3u
/** Return the kernel tick count. */
#define SYS_TICKS          4u
/** Write a0 bytes from the buffer in a1. a0 holds the length. */
#define SYS_WRITE          5u
/** Lock the kernel mutex whose id is in a0. */
#define SYS_MUTEX_LOCK     6u
/** Unlock the kernel mutex whose id is in a0. */
#define SYS_MUTEX_UNLOCK   7u
/** Copy a quadrature sample into the buffer in a0. */
#define SYS_QUAD_READ      8u
/** Copy an IMU sample into the buffer in a0. */
#define SYS_IMU_READ       9u
/** Copy fused Euler angles into the buffer in a0. */
#define SYS_IMU_READ_EULER 10u

/** Kernel mutex used by the demo print tasks. */
#define MUTEX_DEMO 0u

/**
 * @brief Issue one environment call with the given syscall number.
 *
 * Places nr in a7, arg0 in a0, arg1 in a1, and arg2 in a2, then executes
 * ecall. The kernel returns the result in a0. Safe from U-mode and M-mode.
 *
 * @param nr Syscall number such as SYS_YIELD.
 * @param arg0 First argument, or 0 if unused.
 * @param arg1 Second argument, or 0 if unused.
 * @param arg2 Third argument, or 0 if unused.
 * @return Value left in a0 by the kernel handler.
 */
static inline uint32_t syscall3(uint32_t nr, uint32_t arg0, uint32_t arg1,
                                uint32_t arg2)
{
    register uint32_t a0 asm("a0") = arg0;
    register uint32_t a1 asm("a1") = arg1;
    register uint32_t a2 asm("a2") = arg2;
    register uint32_t a7 asm("a7") = nr;

    __asm__ volatile ("ecall"
                      : "+r"(a0)
                      : "r"(a1), "r"(a2), "r"(a7)
                      : "memory");
    return a0;
}

/**
 * @brief Dispatch one syscall from a saved trap frame.
 *
 * Reads the number from a7 and arguments from a0-a2, performs the kernel
 * operation, writes the return value back to frame->a0, and advances mepc
 * past the ecall. Defined in kernel/syscall.c.
 *
 * @param frame Saved register image of the calling task. Must not be NULL.
 */
struct trap_frame;
void syscall_dispatch(struct trap_frame *frame);

#endif
