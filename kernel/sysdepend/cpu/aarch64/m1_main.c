/* kernel/sysdepend/cpu/aarch64/m1_main.c
 * M1 エントリポイント: EL 降下 + UART 確認
 * 後に TK2 本体の knl_main() へ差し替える。
 */

#include <stdint.h>

extern void uart_puts(const char *s);
extern void uart_putc(char c);
extern void m3_run_switch(void);

/* CurrentEL を読んで文字で返すデバッグ用 */
static unsigned int get_current_el(void)
{
    uint64_t v;
    asm volatile("mrs %0, CurrentEL" : "=r"(v));
    return (unsigned int)((v >> 2) & 3);
}

void m1_main(void)
{
    unsigned int el = get_current_el();

    uart_puts("Hello AArch64 TK2\r\n");
    uart_puts("Running at EL");
    uart_putc('0' + (char)el);
    uart_puts("\r\n");

    /* M2 以降: board_init が gic/timer を初期化し devinit.c 経由で tick が出る */
    /* M3 以降: ここで knl_main() を呼ぶ */

    uart_puts("M1 OK\r\n");
    uart_puts("M4 OK\r\n");

    /* M3: 有限回 A/B スイッチ後、ここへ戻る */
    m3_run_switch();

    uart_puts("Idle (WFI). Ctrl+A X to quit QEMU.\r\n");
    for (;;) {
        asm volatile("wfi");
    }
}
