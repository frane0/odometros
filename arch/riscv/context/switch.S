    .section .text
    .globl  sched_switch_if_needed
    .globl  sched_start_first
    .type   sched_switch_if_needed, @function
    .type   sched_start_first, @function

/**
 * @brief Switch stacks if the scheduler requested a context switch.
 *
 * If sched_need_switch is clear, returns immediately. Otherwise clears the
 * flag, saves the current sp into sched_current->sp when a current task
 * exists, copies sched_next into sched_current, and loads sp from the new
 * task. Called from trap_entry after trap_handler().
 *
 * No C parameters. Returns to trap_entry on the (possibly new) stack.
 */
sched_switch_if_needed:
    la      t0, sched_need_switch
    lw      t1, 0(t0)
    beqz    t1, 1f
    sw      zero, 0(t0)

    la      t0, sched_current
    lw      t1, 0(t0)
    beqz    t1, 2f
    sw      sp, 0(t1)

2:
    la      t0, sched_next
    lw      t1, 0(t0)
    la      t2, sched_current
    sw      t1, 0(t2)
    lw      sp, 0(t1)
1:
    ret

/**
 * @brief Enter the first scheduled task.
 *
 * Loads sp from sched_current, restores mepc, mstatus, and the integer
 * registers from that task's trap_frame, pops the 144-byte frame, and
 * mret into the task entry. Called from sched_start(). Does not return.
 *
 * No C parameters.
 */
sched_start_first:
    la      t0, sched_current
    lw      t1, 0(t0)
    lw      sp, 0(t1)

    lw      t0, 120(sp)
    csrw    mepc, t0
    lw      t0, 124(sp)
    csrw    mstatus, t0

    lw      ra,   0(sp)
    lw      gp,   4(sp)
    lw      tp,   8(sp)
    lw      t0,  12(sp)
    lw      t1,  16(sp)
    lw      t2,  20(sp)
    lw      s0,  24(sp)
    lw      s1,  28(sp)
    lw      a0,  32(sp)
    lw      a1,  36(sp)
    lw      a2,  40(sp)
    lw      a3,  44(sp)
    lw      a4,  48(sp)
    lw      a5,  52(sp)
    lw      a6,  56(sp)
    lw      a7,  60(sp)
    lw      s2,  64(sp)
    lw      s3,  68(sp)
    lw      s4,  72(sp)
    lw      s5,  76(sp)
    lw      s6,  80(sp)
    lw      s7,  84(sp)
    lw      s8,  88(sp)
    lw      s9,  92(sp)
    lw      s10, 96(sp)
    lw      s11, 100(sp)
    lw      t3,  104(sp)
    lw      t4,  108(sp)
    lw      t5,  112(sp)
    lw      t6,  116(sp)

    addi    sp, sp, 144
    mret
