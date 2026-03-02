#ifndef PLATFORM_H
#define PLATFORM_H

/* QEMU virt machine memory map */
#define CLINT_BASE      0x02000000UL
#define CLINT_MTIMECMP  (CLINT_BASE + 0x4000)
#define CLINT_MTIME     (CLINT_BASE + 0xBFF8)

#define PLIC_BASE       0x0C000000UL

#define UART0_BASE      0x10000000UL

#define DRAM_BASE       0x80000000UL
#define DRAM_SIZE       (128 * 1024 * 1024)  /* 128 MB */

/* Timer frequency: QEMU virt uses 10 MHz */
#define TIMER_FREQ      10000000UL
#define TICK_HZ         100
#define TICK_INTERVAL   (TIMER_FREQ / TICK_HZ)

/* NS16550A UART registers */
#define UART_THR        0x00  /* Transmit Holding Register */
#define UART_RBR        0x00  /* Receive Buffer Register */
#define UART_IER        0x01  /* Interrupt Enable Register */
#define UART_FCR        0x02  /* FIFO Control Register */
#define UART_LCR        0x03  /* Line Control Register */
#define UART_LSR        0x05  /* Line Status Register */
#define UART_LSR_TX_EMPTY  (1 << 5)

/* Max tasks */
#define MAX_TASKS       16
#define TASK_STACK_SIZE 4096
#define NUM_PRIORITIES  8

/* Syscall numbers */
#define SYS_YIELD       0
#define SYS_MUTEX_LOCK  1
#define SYS_MUTEX_UNLOCK 2
#define SYS_SEM_WAIT    3
#define SYS_SEM_POST    4
#define SYS_QUEUE_SEND  5
#define SYS_QUEUE_RECV  6
#define SYS_EXIT        7

#endif /* PLATFORM_H */
