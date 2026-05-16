/* virt_tk_timer.c — bridge QEMU virt timer to T-Kernel timer_handler */

#include <tk/typedef.h>

#include "m5b_trace.h"

extern void timer_init(unsigned int hz);
extern void timer_handler(void);
IMPORT RELTIM_U TIMER_PERIOD;

void virt_timer_init_for_tk(void)
{
    timer_init(100);
}

void virt_timer_on_irq_tk(void)
{
    /* timer_initialize() 前は timer_queue 未初期化 — 割込みで触らない */
    if (TIMER_PERIOD == 0) {
        return;
    }
    /* tk_ext_tsk → force_dispatch まで dispatch() させない */
    if (m5b_ext_tsk_hold_int) {
        return;
    }
    timer_handler();
}
