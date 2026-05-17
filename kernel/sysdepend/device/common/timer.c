#include <stdint.h>

#define CNTFRQ_EL0      "cntfrq_el0"
#define CNTP_CTL_EL0    "cntp_ctl_el0"
#define CNTP_TVAL_EL0   "cntp_tval_el0"
#define CNTKCTL_EL1     "cntkctl_el1"

#define CTL_ENABLE      (1ULL << 0)

static uint64_t g_timer_freq;
static uint32_t g_timer_tval;

void timer_init(unsigned int hz)
{
    asm volatile("mrs %0, " CNTFRQ_EL0 : "=r"(g_timer_freq));

    if (hz == 0) { hz = 1; }
    g_timer_tval = (uint32_t)(g_timer_freq / (uint64_t)hz);

    {
        uint64_t v;
        asm volatile("mrs %0, " CNTKCTL_EL1 : "=r"(v));
        v |= (1ULL << 0) | (1ULL << 1);
        asm volatile("msr " CNTKCTL_EL1 ", %0" :: "r"(v));
    }

    asm volatile("msr " CNTP_CTL_EL0 ", %0" :: "r"(0ULL));
    asm volatile("isb");
    asm volatile("msr " CNTP_TVAL_EL0 ", %0" :: "r"((uint64_t)g_timer_tval));
    asm volatile("isb");
    asm volatile("msr " CNTP_CTL_EL0 ", %0" :: "r"(CTL_ENABLE));
    asm volatile("isb");
}

void timer_on_irq(void)
{
    asm volatile("msr " CNTP_TVAL_EL0 ", %0" :: "r"((uint64_t)g_timer_tval));
    asm volatile("isb");

#if defined(DEBUG_TICK)
    extern void uart_puts(const char *);
    uart_puts("tick\r\n");
#endif
}
