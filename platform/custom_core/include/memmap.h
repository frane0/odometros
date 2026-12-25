#ifndef ODOMETROS_CUSTOM_MEMMAP_H
#define ODOMETROS_CUSTOM_MEMMAP_H

/** On-chip RAM base. Reset fetches this address. */
#define CUSTOM_RAM_BASE         0x00000000u
/** On-chip RAM size in bytes. */
#define CUSTOM_RAM_SIZE         0x00008000u

/** External interrupt controller base. */
#define CUSTOM_IRQ_BASE         0x10000000u
/** Machine timer base. */
#define CUSTOM_TIMER_BASE       0x10000010u
/** UART0 base, BNO055. */
#define CUSTOM_UART0_BASE       0x10001000u
/** UART1 base, telemetry and shell console. */
#define CUSTOM_UART1_BASE       0x10002000u
/** UART2 base, DE2 RS-232. Unused while the console cable is unavailable. */
#define CUSTOM_UART2_BASE       0x10003000u
/** Console UART. UART1 is used because UART2 is not wired. */
#define CUSTOM_CONSOLE_BASE     CUSTOM_UART1_BASE
/** GPIO base. */
#define CUSTOM_GPIO_BASE        0x10004000u
/** Quadrature decoder base. */
#define CUSTOM_QUAD_BASE        0x10005000u

/** Core clock in Hz. mtime increments once per cycle. */
#define CUSTOM_TIMEBASE_HZ      24074074u

/** IRQ pending/raw source levels. */
#define IRQ_PENDING             (CUSTOM_IRQ_BASE + 0x0u)
/** IRQ source enable. */
#define IRQ_ENABLE              (CUSTOM_IRQ_BASE + 0x4u)
/** Software interrupt pending bit. */
#define IRQ_MSIP                (CUSTOM_IRQ_BASE + 0x8u)

/** Timer mtime low half. */
#define TIMER_MTIME_LO          (CUSTOM_TIMER_BASE + 0x0u)
/** Timer mtime high half. */
#define TIMER_MTIME_HI          (CUSTOM_TIMER_BASE + 0x4u)
/** Timer mtimecmp low half. */
#define TIMER_MTIMECMP_LO       (CUSTOM_TIMER_BASE + 0x8u)
/** Timer mtimecmp high half. */
#define TIMER_MTIMECMP_HI       (CUSTOM_TIMER_BASE + 0xcu)

/** UART register index stride in bytes. */
#define UART_REG_STRIDE         4u
/** UART receive/transmit holding register index. */
#define UART_RBR_THR            0u
/** UART interrupt enable / divisor high. */
#define UART_IER_DLM            1u
/** UART interrupt identification / FIFO control. */
#define UART_IIR_FCR            2u
/** UART line control. */
#define UART_LCR                3u
/** UART modem control. */
#define UART_MCR                4u
/** UART line status. */
#define UART_LSR                5u

/** Line status: receive data ready. */
#define UART_LSR_DR             (1u << 0)
/** Line status: transmit holding register empty. */
#define UART_LSR_THRE           (1u << 5)
/** Line control: 8 data bits, no parity, one stop bit. */
#define UART_LCR_8N1            0x03u
/** Line control: divisor latch access. */
#define UART_LCR_DLAB           0x80u
/** Divisor for 115200 8N1 at CUSTOM_TIMEBASE_HZ. */
#define UART_BAUD_DIVISOR       13u

#endif
