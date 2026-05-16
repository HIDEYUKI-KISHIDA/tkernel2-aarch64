/* cpu_init.c — EL1 board init + T-Kernel cpu_initialize (M5b) */

#include <stdint.h>

extern void vbar_setup(void);

#define SCTLR_M     (1ULL << 0)
#define SCTLR_C     (1ULL << 2)
#define SCTLR_I     (1ULL << 12)

void cpu_el1_init(void)
{
    uint64_t v;

    asm volatile("mrs %0, cpacr_el1" : "=r"(v));
    v &= ~(3ULL << 20);
    v |=  (1ULL << 20);
    asm volatile("msr cpacr_el1, %0" :: "r"(v));
    asm volatile("isb");

    asm volatile("mrs %0, sctlr_el1" : "=r"(v));
    v &= ~(SCTLR_M | SCTLR_C | SCTLR_I);
    asm volatile("msr sctlr_el1, %0" :: "r"(v));
    asm volatile("isb");

    vbar_setup();
}

#if defined(M5B_TKERNEL)
#include "kernel.h"
#include "task.h"
#include "cpu_insn.h"

EXPORT MONHDR SaveMonHdr;
EXPORT ATR available_cop;

EXPORT ER cpu_initialize(void)
{
    available_cop = TA_NULL;
    SaveMonHdr.default_hdr = 0;
    return E_OK;
}

EXPORT void cpu_shutdown(void)
{
}

EXPORT void request_tex(TCB *tcb)
{
    if (tcb != 0 && tcb->isysmode == 0) {
        tcb->reqdct = 1;
    }
}
#endif
