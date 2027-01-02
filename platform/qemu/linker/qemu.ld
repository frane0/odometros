/* QEMU virt RAM: 128 MB at 0x80000000.
 * -bios none -kernel loads this ELF. Reset code stays in .text.start
 * at the start of RAM so the same layout idea works on the FPGA later.
 *
 * User text and rodata sit in one TOR window. U-mode stacks live in
 * .ustacks, each 1 KiB and 1 KiB-aligned so a NAPOT PMP entry can cover
 * exactly one stack. The top 16 KB is the boot stack. Compile C with
 * -msmall-data-limit=0.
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
    } > ram

    . = ALIGN(4);
    _user_rx_start = .;

    .utext : {
        *(.utext .utext.*)
        *ulib.c.o(.text .text.*)
        *fixed.c.o(.text .text.*)
        *demo.c.o(.text .text.*)
        *odometry.c.o(.text .text.*)
        *enctest.c.o(.text .text.*)
        *imutest.c.o(.text .text.*)
        *iso.c.o(.text .text.*)
        *libgcc.a:(.text .text.*)
    } > ram

    .urodata : ALIGN(4) {
        *(.urodata .urodata.*)
        *ulib.c.o(.rodata .rodata.* .srodata .srodata.*)
        *fixed.c.o(.rodata .rodata.* .srodata .srodata.*)
        *demo.c.o(.rodata .rodata.* .srodata .srodata.*)
        *odometry.c.o(.rodata .rodata.* .srodata .srodata.*)
        *enctest.c.o(.rodata .rodata.* .srodata .srodata.*)
        *imutest.c.o(.rodata .rodata.* .srodata .srodata.*)
        *iso.c.o(.rodata .rodata.* .srodata .srodata.*)
        *libgcc.a:(.rodata .rodata.* .srodata .srodata.*)
    } > ram

    . = ALIGN(4);
    _user_rx_end = .;

    .text.kernel : {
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

    .ustacks (NOLOAD) : ALIGN(1024) {
        _ustacks_start = .;
        *(.ustacks)
        . = ALIGN(1024);
        _ustacks_end = .;
    } > ram

    _ram_end = ORIGIN(ram) + LENGTH(ram);
    _stack_top = _ram_end;
    _stack_bottom = _ram_end - STACK_SIZE;

    ASSERT(_stack_top % 16 == 0, "stack must be 16-byte aligned")
    ASSERT(_ustacks_end <= _stack_bottom, "code, data and stacks overlap the boot stack")
    ASSERT(_user_rx_start % 4 == 0, "user RX start must be 4-byte aligned")
    ASSERT(_user_rx_end % 4 == 0, "user RX end must be 4-byte aligned")
    ASSERT(_ustacks_start % 1024 == 0, "user stacks must be 1 KiB aligned")

    /DISCARD/ : {
        *(.eh_frame .eh_frame.*)
        *(.comment)
        *(.riscv.attributes)
    }
}
