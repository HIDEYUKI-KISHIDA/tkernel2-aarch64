#include <stdint.h>
#include "board_hw.h"

extern unsigned int gic_ack(void);
extern void         gic_eoi(unsigned int irq);

#if defined(M5B_TKERNEL)
extern void virt_timer_on_irq_tk(void);
#else
extern void timer_on_irq(void);
#endif

#define GIC_SPURIOUS   1023

void irq_handler(void)
{
    unsigned int irq = gic_ack();

    if (irq == GIC_SPURIOUS) { return; }

    switch (irq) {
    case BOARD_TIMER_IRQ:
#if defined(M5B_TKERNEL)
        virt_timer_on_irq_tk();
#else
        timer_on_irq();
#endif
        break;
    default:
        break;
    }

    gic_eoi(irq);
}
