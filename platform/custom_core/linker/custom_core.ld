/* On-chip RAM of the custom core: 32 KB at 0x00000000.
 * Reset fetches address 0. Put the first instructions in .text.start.
 * The FPGA loader ignores the ELF entry point and uses a raw word image
 * of this RAM, so the first word of the image must be the reset code.
 *
 * The top 4 KB is the stack. Load sp from _stack_top and do not allocate
 * another stack in .bss. Peripheral addresses are not described here.
 * Compile C with -msmall-data-limit=0.
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    ram (rwx) : ORIGIN = 0x00000000, LENGTH = 32K
}

STACK_SIZE = 4K;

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
