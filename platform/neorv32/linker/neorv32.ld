/* On-chip RAM of the custom core: 32 KB at 0x00000000.
 * Reset fetches address 0. Put the first instructions in .text.start.
 * The FPGA loader ignores the ELF entry point and uses a raw word image
 * of this RAM, so the first word of the image must be the reset code.
 *
 * Task stacks live in .bss. The boot stack at the top of RAM is only used
 * until the scheduler starts. Compile C with -msmall-data-limit=0.
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    ram (rwx) : ORIGIN = 0x00000000, LENGTH = 32K
}

STACK_SIZE = 512;

SECTIONS
{
    . = ORIGIN(ram);

    .text : {
        KEEP(*(.text.start))
        KEEP(*(.text.trap))
        *(.text .text.*)
    } > ram

    .rodata : ALIGN(4) {
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
    } > ram

    .data : ALIGN(4) {
        _data_start = .;
        *(.data .data.*)
        *(.sdata .sdata.*)
        _data_end = .;
    } > ram
    _data_lma = LOADADDR(.data);

    .bss (NOLOAD) : ALIGN(4) {
        _bss_start = .;
        *(.bss .bss.*)
        *(.sbss .sbss.*)
        *(COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > ram

    _ram_end = ORIGIN(ram) + LENGTH(ram);
    _stack_top = _ram_end;
    _stack_bottom = _ram_end - STACK_SIZE;

    ASSERT(_stack_top % 16 == 0, "stack must be 16-byte aligned")
    ASSERT(_bss_end <= _stack_bottom, "code, data and bss overlap the stack")

    /DISCARD/ : {
        *(.eh_frame .eh_frame.*)
        *(.comment)
        *(.riscv.attributes)
    }
}
