/* PL011 UART — board bases from board_hw.h (virt / rpi4) */

#include <stdint.h>
#include "board_hw.h"

#define UART_DR    (*(volatile uint32_t *)(BOARD_UART_BASE + 0x00))
#define UART_FR    (*(volatile uint32_t *)(BOARD_UART_BASE + 0x18))
#define UART_IBRD  (*(volatile uint32_t *)(BOARD_UART_BASE + 0x24))
#define UART_FBRD  (*(volatile uint32_t *)(BOARD_UART_BASE + 0x28))
#define UART_LCR_H (*(volatile uint32_t *)(BOARD_UART_BASE + 0x2C))
#define UART_CR    (*(volatile uint32_t *)(BOARD_UART_BASE + 0x30))
#define UART_IMSC  (*(volatile uint32_t *)(BOARD_UART_BASE + 0x38))

#define FR_TXFF    (1u << 5)
#define FR_RXFE    (1u << 4)
#define CR_UARTEN  (1u << 0)
#define CR_TXE     (1u << 8)
#define CR_RXE     (1u << 9)
#define LCR_FEN    (1u << 4)
#define LCR_WLEN8  (3u << 5)

#if defined(BOARD_RPI4)
#define UART_CLK_HZ  48000000u
#define UART_BAUD    115200u
#endif

#if defined(BOARD_RPI5)
/* RP1 UART: firmware sets clock; 8N1 without divisors works for early bring-up */
#endif

void uart_pl011_init(void)
{
#if defined(BOARD_RPI4)
    uint32_t div, frac;

    UART_CR = 0;
    div = (UART_CLK_HZ + (8u * UART_BAUD) / 2u) / (8u * UART_BAUD);
    if (div == 0u) { div = 1u; }
    frac = ((UART_CLK_HZ * 64u) / (UART_BAUD * div) + 1u) / 2u;
    if (frac >= 64u) { frac = 0; }
    UART_IBRD = div;
    UART_FBRD = frac;
    UART_LCR_H = LCR_FEN | LCR_WLEN8;
    UART_IMSC = 0;
    UART_CR = CR_UARTEN | CR_TXE | CR_RXE;
#elif defined(BOARD_RPI5)
    UART_CR = 0;
    UART_LCR_H = LCR_FEN | LCR_WLEN8;
    UART_IMSC = 0;
    UART_CR = CR_UARTEN | CR_TXE | CR_RXE;
#else
    UART_CR = 0;
    UART_LCR_H = LCR_FEN | LCR_WLEN8;
    UART_IMSC = 0;
    UART_CR = CR_UARTEN | CR_TXE | CR_RXE;
#endif
}

void uart_putc(char c)
{
    while (UART_FR & FR_TXFF) { }
    UART_DR = (uint32_t)(unsigned char)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') { uart_putc('\r'); }
        uart_putc(*s++);
    }
}

int uart_getc(void)
{
    if (UART_FR & FR_RXFE) { return -1; }
    return (int)(UART_DR & 0xFF);
}
