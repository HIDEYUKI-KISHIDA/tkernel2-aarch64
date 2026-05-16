/* kernel/sysdepend/device/virt_a64/gic_v2.c
 * GICv2 最小初期化（M2）
 *
 * 修正点（仕様書 v0.3 比）:
 *   - GICD_IGROUPR への RMW(|=) を廃止し、ビット単位の安全な書き込みに変更
 *   - 初期化シーケンスをGICv2 spec に沿った順序に整理
 *   - PPI (IRQ 16-31) は banked レジスタであることを明記
 *   - PPIの ISENABLER は GICD_ISENABLER(0) のビット [30] を操作
 *
 * GICv2 QEMU virt アドレス（§4 確定値）:
 *   GICD_BASE = 0x08000000
 *   GICC_BASE = 0x08010000
 *
 * タイマ IRQ:
 *   Generic Timer PPI = 30（Non-secure Physical Timer）
 *   PPIは全CPUにbanked。GICD_ISENABLER(0) bit[30] = IRQ30 enable。
 */

#include <stdint.h>

#define GICD_BASE  0x08000000UL
#define GICC_BASE  0x08010000UL

/* Distributor レジスタ */
#define GICD_CTLR           (*(volatile uint32_t *)(GICD_BASE + 0x000))
#define GICD_TYPER          (*(volatile uint32_t *)(GICD_BASE + 0x004))
#define GICD_IGROUPR(n)     (*(volatile uint32_t *)(GICD_BASE + 0x080 + 4*(n)))
#define GICD_ISENABLER(n)   (*(volatile uint32_t *)(GICD_BASE + 0x100 + 4*(n)))
#define GICD_ICENABLER(n)   (*(volatile uint32_t *)(GICD_BASE + 0x180 + 4*(n)))
#define GICD_IPRIORITYR(n)  (*(volatile uint32_t *)(GICD_BASE + 0x400 + 4*(n)))

/* CPU Interface レジスタ */
#define GICC_CTLR           (*(volatile uint32_t *)(GICC_BASE + 0x000))
#define GICC_PMR            (*(volatile uint32_t *)(GICC_BASE + 0x004))
#define GICC_BPR            (*(volatile uint32_t *)(GICC_BASE + 0x008))
#define GICC_IAR            (*(volatile uint32_t *)(GICC_BASE + 0x00C))
#define GICC_EOIR           (*(volatile uint32_t *)(GICC_BASE + 0x010))
#define GICC_RPR            (*(volatile uint32_t *)(GICC_BASE + 0x014))

#define TIMER_IRQ           30      /* Generic Timer Non-secure PPI */

/* IRQ → IGROUPR/ISENABLER インデックスとビット */
#define IRQ_REG(irq)        ((irq) / 32)
#define IRQ_BIT(irq)        (1u << ((irq) % 32))

void gic_v2_init(void)
{
    uint32_t typer, irq_lines;

    /* 1. Distributor と CPU interface を無効化 */
    GICD_CTLR = 0;
    GICC_CTLR = 0;

    /* 2. Distributor が持つ IRQ 数を確認 */
    typer = GICD_TYPER;
    irq_lines = ((typer & 0x1F) + 1) * 32;  /* 最大 IRQ 数 */
    (void)irq_lines;                          /* M2 では未使用 */

    /* 3. SGI/PPI (IRQ 0-31) を Group0 へ設定
     *    Group0 = セキュア割込み（FIQ ルーティング可）
     *    Group1 = 非セキュア割込み（IRQ ルーティング）
     *    ここでは全割込みを Group0 にして GICC_CTLR.EnableGrp0=1 で有効化する。
     *    ※仕様書 v0.3 は Group1 に設定していたが、GICv2 では
     *      EL1 Non-secure で Group1 を受けるには NS ビット設定も必要。
     *      QEMU virt(NS=0 環境) では Group0 の方が確実。
     */
    GICD_IGROUPR(0) = 0x00000000u;   /* IRQ 0-31: Group0 */

    /* 4. タイマ PPI (IRQ 30) の優先度を最高に設定 */
    /* IPRIORITYR は 8bit/IRQ、4 IRQ/word → IRQ30 は word[7], byte[2] */
    {
        volatile uint32_t *p = &GICD_IPRIORITYR(TIMER_IRQ / 4);
        uint32_t shift = (TIMER_IRQ % 4) * 8;
        uint32_t v = *p;
        v &= ~(0xFFu << shift);
        v |=  (0x00u << shift);      /* 優先度 0 = 最高 */
        *p = v;
    }

    /* 5. タイマ PPI (IRQ 30) を有効化
     *    ISENABLER はビットセットのみ有効（ビットクリアは ICENABLER）。
     *    RMW 不要: set-only レジスタ。
     */
    GICD_ISENABLER(IRQ_REG(TIMER_IRQ)) = IRQ_BIT(TIMER_IRQ);

    /* 6. CPU Interface の Priority Mask を最低優先度より高い値に設定
     *    0xFF = すべての割込みを通過させる（最低フィルタ）
     */
    GICC_PMR = 0xFF;

    /* 7. Binary Point = 0（全ビットをグループ優先度として使う） */
    GICC_BPR = 0;

    /* 8. CPU Interface 有効化（Group0 有効） */
    GICC_CTLR = 1;      /* EnableGrp0=1 */

    /* 9. Distributor 有効化（Group0 有効） */
    GICD_CTLR = 1;      /* EnableGrp0=1 */
}

/* IRQ 番号取得（IAR 読み出し = Acknowledge）
 * 返値: IRQ ID (0–1019) または 1023 (スプリアス)
 */
unsigned int gic_ack(void)
{
    return GICC_IAR & 0x3FFu;
}

/* EOI 送信（EOIR 書き込み = 処理完了通知）
 * irq: gic_ack() が返した IRQ ID
 */
void gic_eoi(unsigned int irq)
{
    GICC_EOIR = irq & 0x3FFu;
}
