#include "platform.h"
#include <stdint.h>

#define UART0 ((volatile uint8_t *)UART0_BASE)

void uart_init(void)
{
    /* Disable interrupts */
    UART0[UART_IER] = 0x00;
    /* Enable FIFO, clear, 1-byte threshold */
    UART0[UART_FCR] = 0x07;
    /* 8 bits, no parity, 1 stop bit */
    UART0[UART_LCR] = 0x03;
}

void uart_putc(char c)
{
    while ((UART0[UART_LSR] & UART_LSR_TX_EMPTY) == 0)
        ;
    UART0[UART_THR] = c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n')
            uart_putc('\r');
        uart_putc(*s++);
    }
}

void uart_put_hex(uint32_t val)
{
    const char hex[] = "0123456789abcdef";
    uart_puts("0x");
    for (int i = 28; i >= 0; i -= 4)
        uart_putc(hex[(val >> i) & 0xf]);
}

void uart_put_dec(uint32_t val)
{
    char buf[12];
    int i = 0;
    if (val == 0) {
        uart_putc('0');
        return;
    }
    while (val > 0) {
        buf[i++] = '0' + (val % 10);
        val /= 10;
    }
    while (--i >= 0)
        uart_putc(buf[i]);
}
