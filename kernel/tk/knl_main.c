/* kernel/tk/knl_main.c — entry after board_init */

extern void uart_puts(const char *s);

#if defined(M5B_TKERNEL)
extern void tk_port_boot(void);

void knl_main(void)
{
    uart_puts("Hello AArch64 TK2\r\n");
    uart_puts("Running at EL1\r\n");
    tk_port_boot();
}
#else
extern void m5_run_tk_task(void);

void knl_main(void)
{
    uart_puts("Hello AArch64 TK2\r\n");
    uart_puts("Running at EL1\r\n");
    uart_puts("M5 knl_main\r\n");
    m5_run_tk_task();
    uart_puts("Idle (WFI). Ctrl+A X to quit QEMU.\r\n");
    for (;;) {
        asm volatile("wfi");
    }
}
#endif
