/* kernel/sysdepend/cpu/aarch64/mmu.c — M4 identity map (board-specific L1 layout) */

#include <stdint.h>
#include "mmu.h"
#include "board_hw.h"

/* AArch64 stage-1 block descriptor (1GB @ level 1, TCR.SL0=1) */
#define PTE_TYPE_BLOCK   (1ULL)
#define PTE_AF           (1ULL << 10)
#define PTE_NS           (1ULL << 5)
#define PTE_SH_INNER     (3ULL << 8)

#define PTE_ATTR_NORM    (0ULL << 2)
#define PTE_ATTR_DEV     (1ULL << 2)   /* MAIR attr index 1 */

#define PTE_BLOCK(pa, attr, sh) \
    ((uint64_t)(pa) | PTE_TYPE_BLOCK | PTE_AF | PTE_NS | \
     (uint64_t)(attr) | (uint64_t)(sh))

/* Attr0=Normal 0xFF, Attr1=Device-nGnRnE 0x00 (§9.13 / B7) */
#define MAIR_EL1_SETUP   (0xFFULL | (0x00ULL << 8))

/* T0SZ=25, SL0=01 (L1 root), IRGN/ORGN WB, SH0 inner, TG0=4K, IPS=40-bit */
#define TCR_EL1_SETUP    ((25ULL << 0) | (1ULL << 6) | (1ULL << 8) | \
                          (1ULL << 10) | (3ULL << 12) | (0ULL << 14) | \
                          (2ULL << 32))

#define NUM_L1  512u

static uint64_t g_mmu_l1[NUM_L1]
    __attribute__((section(".mmu_bss"), aligned(4096)));

static void mmu_build_tables(void)
{
    unsigned int i;

    for (i = 0; i < NUM_L1; i++) {
        uint64_t pa = (uint64_t)i << 30;
        int is_device;
#if defined(BOARD_RPI4) || defined(BOARD_RPI5)
        /* Pi 4: MMIO @ 0xC0000000+; Pi 5: SoC/PCIe MMIO in high 1GB slots */
        is_device = (i >= BOARD_MMU_DEV_L1_END);
#else
        /* QEMU virt: MMIO in low 1GB (L1 index 0) */
        is_device = (i < BOARD_MMU_DEV_L1_END);
#endif
        if (is_device) {
            g_mmu_l1[i] = PTE_BLOCK(pa, PTE_ATTR_DEV, 0);
        } else {
            g_mmu_l1[i] = PTE_BLOCK(pa, PTE_ATTR_NORM, PTE_SH_INNER);
        }
    }
    asm volatile("dsb sy" ::: "memory");
}

void mmu_sctlr_enable_m(void);

void mmu_init_identity(void)
{
    uint64_t ttbr = (uint64_t)(uintptr_t)g_mmu_l1;

    mmu_build_tables();

    asm volatile("msr mair_el1, %0" :: "r"(MAIR_EL1_SETUP));
    asm volatile("msr tcr_el1, %0" :: "r"(TCR_EL1_SETUP));
    asm volatile("dsb sy");

    asm volatile("msr ttbr0_el1, %0" :: "r"(ttbr));
    asm volatile("isb");

    asm volatile("tlbi vmalle1");
    asm volatile("dsb sy");
    asm volatile("isb");

    asm volatile("ic iallu");
    asm volatile("dsb sy");
    asm volatile("isb");

    mmu_sctlr_enable_m();
}
