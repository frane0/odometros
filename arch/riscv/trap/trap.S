    .section .text.trap, "ax"
    .globl  trap_entry
    .align  2
    .type   trap_entry, @function

/**
 * @brief Machine-mode trap entry.
 *
 * Saves a 144-byte trap_frame on the interrupted task stack, records the
 * pre-trap stack pointer, then switches to the kernel IRQ stack held in
 * mscratch. C handlers run on that kernel stack. After scheduling and PMP
 * programming, restores the selected task frame and returns with mret.
 *
 * Entered from hardware via mtvec. No C parameters. Does not return to a
 * C caller.
 */
trap_entry:
    addi    sp, sp, -144

    sw      ra,   0(sp)
    sw      gp,   4(sp)
    sw      tp,   8(sp)
    sw      t0,  12(sp)
    sw      t1,  16(sp)
    sw      t2,  20(sp)
    sw      s0,  24(sp)
    sw      s1,  28(sp)
    sw      a0,  32(sp)
    sw      a1,  36(sp)
    sw      a2,  40(sp)
    sw      a3,  44(sp)
    sw      a4,  48(sp)
    sw      a5,  52(sp)
    sw      a6,  56(sp)
    sw      a7,  60(sp)
    sw      s2,  64(sp)
    sw      s3,  68(sp)
    sw      s4,  72(sp)
    sw      s5,  76(sp)
    sw      s6,  80(sp)
    sw      s7,  84(sp)
    sw      s8,  88(sp)
    sw      s9,  92(sp)
    sw      s10, 96(sp)
    sw      s11, 100(sp)
    sw      t3,  104(sp)
    sw      t4,  108(sp)
    sw      t5,  112(sp)
    sw      t6,  116(sp)

    csrr    t0, mepc
    sw      t0, 120(sp)
    csrr    t0, mstatus
    sw      t0, 124(sp)
    addi    t0, sp, 144
    sw      t0, 128(sp)

    la      t0, trap_frame_sp
    sw      sp, 0(t0)

    la      t1, sched_current
    lw      t2, 0(t1)
    beqz    t2, 1f
    sw      sp, 0(t2)
1:
    csrr    sp, mscratch

    lw      a0, 0(t0)
    call    trap_handler
    call    sched_switch_if_needed
    call    pmp_apply_current

    la      t0, sched_current
    lw      t1, 0(t0)
    beqz    t1, 2f
    lw      sp, 0(t1)
    j       3f
2:
    la      t0, trap_frame_sp
    lw      sp, 0(t0)
3:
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

    lw      sp, 128(sp)
    mret

    .size   trap_entry, . - trap_entry
