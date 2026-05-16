/* kernel/sysdepend/cpu/aarch64/m3_switch.c
 * M3: cooperative context switch (two tasks, bounded A/B)
 */

#include <stdint.h>
#include "cpu_attr.h"

extern void uart_putc(char c);
extern void uart_puts(const char *s);
extern void knl_dispatch(TSKCTXB *cur, TSKCTXB *nxt);
extern uint64_t knl_task_start_frame(uint64_t stack_top, void (*entry)(void));

#define TASK_STACK_SIZE  4096u
#define M3_AB_ROUNDS     4u

static TSKCTXB tcb_main;
static TSKCTXB tcb_a;
static TSKCTXB tcb_b;
static uint8_t stack_a[TASK_STACK_SIZE] __attribute__((aligned(16)));
static uint8_t stack_b[TASK_STACK_SIZE] __attribute__((aligned(16)));

static volatile unsigned int g_m3_switches;

static void irq_save(void)
{
    asm volatile("msr daifset, #0x3" ::: "memory");
}

static void irq_restore(void)
{
    asm volatile("msr daifclr, #0x3" ::: "memory");
}

static void m3_pause(void)
{
    volatile uint32_t n;

    for (n = 0; n < 500000u; n++) {
        asm volatile("" ::: "memory");
    }
}

static void m3_finish_from_task(TSKCTXB *cur)
{
    irq_save();
    knl_dispatch(cur, &tcb_main);
    irq_restore();
    for (;;) {
        asm volatile("wfi");
    }
}

static void task_a(void)
{
    for (;;) {
        if (g_m3_switches >= M3_AB_ROUNDS * 2u) {
            m3_finish_from_task(&tcb_a);
        }
        uart_putc('A');
        m3_pause();
        g_m3_switches++;
        irq_save();
        knl_dispatch(&tcb_a, &tcb_b);
        irq_restore();
    }
}

static void task_b(void)
{
    for (;;) {
        if (g_m3_switches >= M3_AB_ROUNDS * 2u) {
            m3_finish_from_task(&tcb_b);
        }
        uart_putc('B');
        m3_pause();
        g_m3_switches++;
        irq_save();
        knl_dispatch(&tcb_b, &tcb_a);
        irq_restore();
    }
}

void m3_run_switch(void)
{
    uint64_t top_a = (uint64_t)(uintptr_t)&stack_a[TASK_STACK_SIZE];
    uint64_t top_b = (uint64_t)(uintptr_t)&stack_b[TASK_STACK_SIZE];

    g_m3_switches = 0u;

    uart_puts("\r\n[M3] context switch (");
    uart_putc('0' + (char)M3_AB_ROUNDS);
    uart_puts(" rounds A/B)\r\n");

    tcb_a.sp = knl_task_start_frame(top_a, task_a);
    tcb_b.sp = knl_task_start_frame(top_b, task_b);

    irq_save();
    knl_dispatch(&tcb_main, &tcb_a);
    irq_restore();

    uart_puts("[M3] done — back in main (switches=");
    uart_putc('0' + (char)(g_m3_switches % 10u));
    uart_puts(")\r\n\r\n");
}
