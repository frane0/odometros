/* QEMU virt RAM: 128 MB at 0x80000000, which is the default machine.
 * -bios none -kernel jumps to _start. Keep the reset code in .text.start
 * so it sits at the start of RAM, matching the FPGA layout.
 *
 * The top 16 KB is the stack. Load sp from _stack_top and do not allocate
 * another stack in .bss. If you pass -m to QEMU, change LENGTH to match.
 * Peripheral addresses are not described here.
 * Compile C with -msmall-data-limit=0.
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    ram (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

STACK_SIZE = 16K;

SECTIONS
{
    .text : {
        KEEP(*(.text.start))
        *(.text .text.*)
    } > ram

    .rodata : ALIGN(4) {
        *(.rodata .rodata.*)
    } > ram

    .data : ALIGN(4) {
        *(.data .data.*)
    } > ram

    .bss (NOLOAD) : ALIGN(4) {
        _bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > ram

    _ram_end = ORIGIN(ram) + LENGTH(ram);
    _stack_top = _ram_end;
    _stack_bottom = _ram_end - STACK_SIZE;

    ASSERT(_bss_end <= _stack_bottom, "code, data and bss overlap the stack")

    /DISCARD/ : {
        *(.eh_frame .eh_frame.*)
        *(.comment)
    }
}
