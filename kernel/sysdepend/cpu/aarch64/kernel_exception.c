/* kernel/sysdepend/cpu/aarch64/kernel_exception.c
 * EL1 同期例外（カーネルパニック）— exception.S から呼ばれる
 */

#include <stdint.h>

#include "m5b_trace.h"

extern void uart_puts(const char *s);
extern void uart_putc(char c);

/* Called from exception.S before stack-heavy work — must use board UART (not virt 0x09000000). */
void el1_sync_early_mark(void)
{
    uart_putc('E');
}

static void uart_put_hex32(uint32_t v)
{
    static const char hex[] = "0123456789abcdef";
    char buf[12];
    int i;

    uart_puts("0x");
    for (i = 28; i >= 0; i -= 4) {
        buf[(28 - i) / 4] = hex[(v >> i) & 0xFu];
    }
    buf[8] = '\0';
    uart_puts(buf);
}

static void uart_put_hex64(uint64_t v)
{
    static const char hex[] = "0123456789abcdef";
    char buf[20];
    int i;

    uart_puts("0x");
    for (i = 60; i >= 0; i -= 4) {
        buf[(60 - i) / 4] = hex[(v >> i) & 0xFULL];
    }
    buf[16] = '\0';
    uart_puts(buf);
}

static const char *ec_name(uint32_t ec)
{
    switch (ec) {
    case 0x20: return "Instruction Abort (lower)";
    case 0x21: return "Instruction Abort (same)";
    case 0x24: return "Data Abort (lower)";
    case 0x25: return "Data Abort (same)";
    case 0x2C: return "Illegal Execution State";
    case 0x30: return "SVC (AArch32)";
    case 0x35: return "SVC (AArch64)";
    case 0x22: return "PC alignment fault";
    default:   return "Unknown EC";
    }
}

void kernel_sync_exception_handler(uint64_t esr, uint64_t elr, uint64_t far)
{
    uint32_t ec = (uint32_t)((esr >> 26) & 0x3Fu);

    m5b_trace('E');
    m5b_trace_dump();

    uart_puts("\r\n!!! KERNEL PANIC: EL1 synchronous exception !!!\r\n");
    uart_puts("EC: ");
    uart_puts(ec_name(ec));
    uart_puts(" (EC=");
    uart_put_hex32(ec);
    uart_puts(")\r\nELR: ");
    uart_put_hex64(elr);
    uart_puts("\r\nFAR: ");
    uart_put_hex64(far);
    uart_puts("\r\nESR: ");
    uart_put_hex64(esr);
    uart_puts("\r\n");

    for (;;) {
        asm volatile("wfi");
    }
}

void kernel_el0_fault_handler(uint64_t esr, uint64_t elr, uint64_t far)
{
    uart_puts("\r\n!!! EL0 fault (not SVC) !!!\r\n");
    uart_puts("ELR: ");
    uart_put_hex64(elr);
    uart_puts(" FAR: ");
    uart_put_hex64(far);
    uart_puts(" ESR: ");
    uart_put_hex64(esr);
    uart_puts("\r\n");
    for (;;) {
        asm volatile("wfi");
    }
}
