    .section .text.start, "ax"
    .globl  _start
    .type   _start, @function

/**
 * @brief Reset entry point.
 *
 * Sets the boot stack, installs trap_entry in mtvec, copies .data if the
 * load and virtual addresses differ, clears .bss, then calls kmain(). If
 * kmain returns, the hart spins forever.
 *
 * No C parameters. Does not return to a caller.
 */
_start:
    /* Stack first so a trap can save a frame, then install mtvec. */
    la      sp, _stack_top
    addi    sp, sp, -16

    la      t0, trap_entry
    csrw    mtvec, t0

    /* Copy .data if LMA and VMA ever diverge. Harmless when they match. */
    la      t0, _data_lma
    la      t1, _data_start
    la      t2, _data_end
1:
    bgeu    t1, t2, 2f
    lw      t3, 0(t0)
    sw      t3, 0(t1)
    addi    t0, t0, 4
    addi    t1, t1, 4
    j       1b

2:
    la      t0, _bss_start
    la      t1, _bss_end
3:
    bgeu    t0, t1, 4f
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       3b

4:
    call    kmain

5:
    j       5b

    .size   _start, . - _start
