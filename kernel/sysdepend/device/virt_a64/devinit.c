/* kernel/sysdepend/device/virt_a64/devinit.c */

#include <stdint.h>
#include "board_config.h"

extern void uart_pl011_init(void);
extern void uart_puts(const char *s);
extern void gic_v2_init(void);
extern void timer_init(unsigned int hz);
extern void mmu_init_identity(void);

static inline void enable_irq(void)
{
    asm volatile("msr daifclr, #0x2" ::: "memory");
}

void board_init(void)
{
    uart_pl011_init();
    uart_puts(BOARD_INIT_TAG "\r\n");
    uart_puts("[board_init] UART OK\r\n");

    gic_v2_init();
    uart_puts("[board_init] GIC OK\r\n");

    mmu_init_identity();
    uart_puts("[board_init] MMU OK\r\n");

    timer_init(1);
    uart_puts("[board_init] Timer OK\r\n");

    enable_irq();
    uart_puts("[board_init] IRQ enabled\r\n");
}
