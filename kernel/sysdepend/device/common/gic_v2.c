/* GICv2 / GIC-400 (Pi 4) — addresses from board_hw.h */

#include <stdint.h>
#include "board_hw.h"

#define GICD_CTLR           (*(volatile uint32_t *)(BOARD_GICD_BASE + 0x000))
#define GICD_TYPER          (*(volatile uint32_t *)(BOARD_GICD_BASE + 0x004))
#define GICD_IGROUPR(n)     (*(volatile uint32_t *)(BOARD_GICD_BASE + 0x080 + 4*(n)))
#define GICD_ISENABLER(n)   (*(volatile uint32_t *)(BOARD_GICD_BASE + 0x100 + 4*(n)))
#define GICD_IPRIORITYR(n)  (*(volatile uint32_t *)(BOARD_GICD_BASE + 0x400 + 4*(n)))
#define GICC_CTLR           (*(volatile uint32_t *)(BOARD_GICC_BASE + 0x000))
#define GICC_PMR            (*(volatile uint32_t *)(BOARD_GICC_BASE + 0x004))
#define GICC_BPR            (*(volatile uint32_t *)(BOARD_GICC_BASE + 0x008))
#define GICC_IAR            (*(volatile uint32_t *)(BOARD_GICC_BASE + 0x00C))
#define GICC_EOIR           (*(volatile uint32_t *)(BOARD_GICC_BASE + 0x010))

#define IRQ_REG(irq)        ((irq) / 32)
#define IRQ_BIT(irq)        (1u << ((irq) % 32))

void gic_v2_init(void)
{
    GICD_CTLR = 0;
    GICC_CTLR = 0;

    GICD_IGROUPR(0) = 0x00000000u;

    {
        volatile uint32_t *p = &GICD_IPRIORITYR(BOARD_TIMER_IRQ / 4);
        uint32_t shift = (BOARD_TIMER_IRQ % 4) * 8;
        uint32_t v = *p;
        v &= ~(0xFFu << shift);
        v |=  (0x00u << shift);
        *p = v;
    }

    GICD_ISENABLER(IRQ_REG(BOARD_TIMER_IRQ)) = IRQ_BIT(BOARD_TIMER_IRQ);

    GICC_PMR = 0xFF;
    GICC_BPR = 0;
    GICC_CTLR = 1;
    GICD_CTLR = 1;
}

unsigned int gic_ack(void)
{
    return GICC_IAR & 0x3FFu;
}

void gic_eoi(unsigned int irq)
{
    GICC_EOIR = irq & 0x3FFu;
}
