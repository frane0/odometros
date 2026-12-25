#include "config.h"
#include "csr.h"
#include "task.h"
#include "trap.h"

#include <stdint.h>

/**
 * @brief Build the initial trap frame for a newly created task.
 *
 * Places a 16-byte-aligned trap_frame at the top of the task stack, zeros
 * it, then sets a0 to the task argument, ra to task_exit, mepc to the task
 * entry, and mstatus so mret returns to machine mode with interrupts
 * previously enabled. task->sp is left pointing at the frame.
 *
 * @param task Task whose stack and entry fields are already filled in.
 */
void trap_frame_init(struct tcb *task)
{
    uint32_t top = (uint32_t)(task->stack + CONFIG_TASK_STACK_SIZE);
    struct trap_frame *frame;
    uint32_t *p;
    uint32_t i;

    top &= ~0xfu;
    top -= sizeof(struct trap_frame);
    frame = (struct trap_frame *)top;
    p = (uint32_t *)frame;
    for (i = 0; i < sizeof(struct trap_frame) / 4u; i++) {
        p[i] = 0;
    }

    frame->a0 = (uint32_t)task->arg;
    frame->ra = (uint32_t)task_exit;
    frame->mepc = (uint32_t)task->entry;
    frame->mstatus = MSTATUS_MPP | MSTATUS_MPIE;
    task->sp = (uint32_t *)frame;
}
