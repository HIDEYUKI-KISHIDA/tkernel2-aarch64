/* kernel/sysdepend/device/virt_a64/irq_handler.c
 * M2: GICv2 IRQ → デバイスディスパッチ
 *
 * exception.S の .Lel1_irq スタブから bl irq_handler で呼ばれる。
 * 戻り時 eret で割込み前のコードへ復帰。
 */

#include <stdint.h>

/* gic_v2.c 公開インタフェース */
extern unsigned int gic_ack(void);
extern void         gic_eoi(unsigned int irq);

/* timer.c 公開インタフェース */
#if defined(M5B_TKERNEL)
extern void virt_timer_on_irq_tk(void);
#else
extern void timer_on_irq(void);
#endif

/* QEMU virt: Generic Timer PPI = IRQ 30 */
#define IRQ_TIMER_PPI   30

/* GICv2 スプリアス割込み ID（IAR が返すダミー値） */
#define GIC_SPURIOUS    1023

void irq_handler(void)
{
    unsigned int irq = gic_ack();

    if (irq == GIC_SPURIOUS) {
        /* スプリアス: EOI 不要、何もしない */
        return;
    }

    switch (irq) {
    case IRQ_TIMER_PPI:
#if defined(M5B_TKERNEL)
        virt_timer_on_irq_tk();
#else
        timer_on_irq();
#endif
        break;
    default:
        /* 未知の IRQ: UART に出力してから EOI */
        /* uart_puts("[irq_handler] unknown IRQ\r\n"); */
        break;
    }

    gic_eoi(irq);
}
