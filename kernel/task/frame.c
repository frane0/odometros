#include "config.h"
#include "csr.h"
#include "task.h"
#include "trap.h"

#include <stdint.h>

/**
 * @brief U-mode task exit stub used as the initial return address.
 *
 * Defined in lib/ulib/ulib.c. Runs in the same privilege as the task.
 */
void task_exit(void);

/**
 * @brief Build the initial trap frame for a newly created task.
 *
 * Places a 16-byte-aligned trap_frame at the top of the task stack, zeros
 * it, then sets a0 to the task argument, ra to task_exit, mepc to the task
 * entry, and mstatus so mret returns to the task privilege with interrupts
 * previously enabled. The saved sp is the stack top after the frame is
 * popped. task->sp is left pointing at the frame.
 *
 * @param task Task whose stack, entry, and privilege fields are already filled.
 */
void trap_frame_init(struct tcb *task)
{
    uint32_t top = (uint32_t)(task->stack + CONFIG_TASK_STACK_SIZE);
    struct trap_frame *frame;
    uint32_t *p;
    uint32_t i;
    uint32_t mpp = (task->priv == TASK_PRIV_M) ? MSTATUS_MPP_M : MSTATUS_MPP_U;

    top &= ~0xfu;
    top -= TRAP_FRAME_SIZE;
    frame = (struct trap_frame *)top;
    p = (uint32_t *)frame;
    for (i = 0; i < TRAP_FRAME_SIZE / 4u; i++) {
        p[i] = 0;
    }

    frame->a0 = (uint32_t)task->arg;
    frame->ra = (uint32_t)task_exit;
    frame->mepc = (uint32_t)task->entry;
    frame->mstatus = mpp | MSTATUS_MPIE;
    frame->sp = (uint32_t)(task->stack + CONFIG_TASK_STACK_SIZE) & ~0xfu;
    task->sp = (uint32_t *)frame;
}
