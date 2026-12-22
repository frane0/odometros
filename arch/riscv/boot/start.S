    .section .text.start, "ax"
    .globl  _start
    .type   _start, @function

_start:
    /* Boot stack sits at the top of RAM; see the platform linker script. */
    la      sp, _stack_top
    addi    sp, sp, -16

    /* QEMU loads the ELF, but BSS is ours to clear. */
    la      t0, _bss_start
    la      t1, _bss_end
1:
    bgeu    t0, t1, 2f
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       1b
2:
    call    kmain

3:
    j       3b

    .size   _start, . - _start
