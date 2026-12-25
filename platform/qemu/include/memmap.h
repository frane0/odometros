#ifndef ODOMETROS_QEMU_MEMMAP_H
#define ODOMETROS_QEMU_MEMMAP_H

/* QEMU virt, 32-bit. RAM base matches qemu.ld. */
#define QEMU_RAM_BASE       0x80000000u
#define QEMU_CLINT_BASE     0x02000000u
#define QEMU_PLIC_BASE      0x0c000000u
#define QEMU_UART0_BASE     0x10000000u

#define CLINT_MTIMECMP      (QEMU_CLINT_BASE + 0x4000u)
#define CLINT_MTIME         (QEMU_CLINT_BASE + 0xbff8u)
#define QEMU_TIMEBASE_HZ    10000000u

/* NS16550 register offsets on virt are 1 byte apart. */
#define UART_RBR_THR        0u
#define UART_IER            1u
#define UART_IIR_FCR        2u
#define UART_LCR            3u
#define UART_MCR            4u
#define UART_LSR            5u

#define UART_LSR_DR         (1u << 0)
#define UART_LSR_THRE       (1u << 5)
#define UART_LCR_8N1        0x03u
#define UART_LCR_DLAB       0x80u

#endif
