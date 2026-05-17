#ifndef BOARD_HW_H
#define BOARD_HW_H

/* Raspberry Pi 4 (BCM2711) — legacy bus addresses (AArch64) */
#define BOARD_UART_BASE       0xFE201000UL   /* PL011 (GPIO 14/15) */
#define BOARD_GICD_BASE       0xFF841000UL   /* GIC-400 distributor */
#define BOARD_GICC_BASE       0xFF842000UL   /* GIC-400 CPU interface */
#define BOARD_TIMER_IRQ       30             /* arch timer PPI */
#define BOARD_KERNEL_LOAD     0x00080000UL   /* typical Pi firmware load */
/* MMU: L1[0..2]=Normal (RAM), L1[3]=Device (peripherals @ 0xC0000000+) */
#define BOARD_MMU_DEV_L1_END  3u

#endif /* BOARD_HW_H */
