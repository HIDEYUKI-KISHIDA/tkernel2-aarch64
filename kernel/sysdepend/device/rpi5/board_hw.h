#ifndef BOARD_HW_H
#define BOARD_HW_H

/*
 * Raspberry Pi 5 (BCM2712) — addresses from Linux bcm2712.dtsi + bare-metal notes
 *
 * GIC-400 (not GICv3): reg 0x107fff9000 (GICD), CPU IF 0x107fffa000
 * Console UART: RP1 PL011 @ PCIe window (needs enable_rp1_uart=1 in config.txt)
 */

#define BOARD_UART_BASE       0x1c00030000UL   /* RP1 UART0 (GPIO header serial) */
#define BOARD_GICD_BASE       0x107fff9000UL
#define BOARD_GICC_BASE       0x107fffa000UL
#define BOARD_TIMER_IRQ       30             /* arch timer PPI */
#define BOARD_KERNEL_LOAD     0x00080000UL
/* First 32GB Normal (RAM); upper 1GB slots Device (SoC MMIO + PCIe/RP1) */
#define BOARD_MMU_DEV_L1_END  8u

/* Optional: BCM2712 on-chip PL011 (not 40-pin header) */
#define BOARD_UART_BCM_BASE   0x107d001000UL

#endif /* BOARD_HW_H */
