/* QEMU virt RAM: 128 MB at 0x80000000.
 * -bios none -kernel loads this ELF. Reset code stays in .text.start
 * at the start of RAM so the same layout idea works on the FPGA later.
 *
 * The top 16 KB is the boot stack. Load sp from _stack_top.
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
