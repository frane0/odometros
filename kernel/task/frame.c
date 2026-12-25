#include "config.h"
#include "csr.h"
#include "task.h"
#include "trap.h"

#include <stdint.h>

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
