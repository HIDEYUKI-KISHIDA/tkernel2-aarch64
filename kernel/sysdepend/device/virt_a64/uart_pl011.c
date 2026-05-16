/* kernel/sysdepend/device/virt_a64/uart_pl011.c
 * PL011 UART（QEMU virt: 0x09000000）
 *
 * QEMU virt は -nographic 時にデフォルト設定済みなので
 * uart_pl011_init は CR/LCR を触らなくても動く。
 * 実機(Pi)向けには baud rate 設定が必要（Pi は mini-UART か PL011 選択）。
 *
 * レジスタオフセット（PL011 TRM DDI0183G）:
 *   0x00 DR   - Data Register
 *   0x18 FR   - Flag Register: [5]=TXFF(TX FIFO full), [4]=RXFE(RX FIFO empty)
 *   0x24 IBRD - Integer Baud Rate Divisor
 *   0x28 FBRD - Fractional Baud Rate Divisor
 *   0x2C LCR_H- Line Control
 *   0x30 CR   - Control Register: [0]=UARTEN, [8]=TXE, [9]=RXE
 */

#include <stdint.h>

#define UART_BASE  0x09000000UL

#define UART_DR    (*(volatile uint32_t *)(UART_BASE + 0x00))
#define UART_FR    (*(volatile uint32_t *)(UART_BASE + 0x18))
#define UART_IBRD  (*(volatile uint32_t *)(UART_BASE + 0x24))
#define UART_FBRD  (*(volatile uint32_t *)(UART_BASE + 0x28))
#define UART_LCR_H (*(volatile uint32_t *)(UART_BASE + 0x2C))
#define UART_CR    (*(volatile uint32_t *)(UART_BASE + 0x30))
#define UART_IMSC  (*(volatile uint32_t *)(UART_BASE + 0x38))

#define FR_TXFF    (1u << 5)        /* TX FIFO full */
#define FR_RXFE    (1u << 4)        /* RX FIFO empty */
#define CR_UARTEN  (1u << 0)
#define CR_TXE     (1u << 8)
#define CR_RXE     (1u << 9)
#define LCR_FEN    (1u << 4)        /* FIFO enable */
#define LCR_WLEN8  (3u << 5)        /* 8-bit word */

void uart_pl011_init(void)
{
    /* QEMU virt: -nographic でホストに繋がっており設定不要。
     * 念のため TX/RX 有効・8N1 に設定する。
     *
     * baud rate は QEMU では無視されるので IBRD/FBRD は触れない。
     * 実機の場合: IBRD = (uart_clk / (16 * baud)), FBRD = 端数
     */
    UART_CR  = 0;                   /* 一旦無効化 */
    UART_LCR_H = LCR_FEN | LCR_WLEN8;
    UART_IMSC  = 0;                 /* 割込みマスク（UART 割込みは使わない） */
    UART_CR  = CR_UARTEN | CR_TXE | CR_RXE;
}

void uart_putc(char c)
{
    /* TX FIFO が空くまで待つ */
    while (UART_FR & FR_TXFF) {
        /* spin */
    }
    UART_DR = (uint32_t)(unsigned char)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

/* 受信（ポーリング）。RX FIFO が空なら -1 を返す。 */
int uart_getc(void)
{
    if (UART_FR & FR_RXFE) {
        return -1;
    }
    return (int)(UART_DR & 0xFF);
}
