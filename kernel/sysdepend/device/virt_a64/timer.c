/* kernel/sysdepend/device/virt_a64/timer.c
 * Generic Timer 初期化・割込みハンドラ（M2）
 *
 * 修正点（仕様書 v0.3 比）:
 *   - CNTP_TVAL_EL0 の 32bit 上限を明示（freq/hz が 2^32 を超えないことを確認）
 *   - timer_on_irq: TVAL 再書込みで ISTATUS クリア（CTL 停止＋uart 遅延は廃止）
 *   - CNTKCTL_EL1 設定を追加（EL0 から物理タイマカウンタを読めるよう設定）
 *
 * 使用レジスタ:
 *   CNTFRQ_EL0   - タイマ周波数（Hz）。EL1/EL0 から読み取り専用。
 *   CNTP_CTL_EL0 - 物理タイマ制御: [0]=ENABLE, [1]=IMASK, [2]=ISTATUS
 *   CNTP_TVAL_EL0- 物理タイマ値（32bit）: 書き込みで (CVAL = CNT + TVAL) を設定
 *   CNTKCTL_EL1  - EL0 タイマアクセス制御
 *
 * QEMU virt の CNTFRQ:
 *   デフォルト 62,500,000 Hz（62.5 MHz）。
 *   hz=1 なら tval = 62,500,000 < 2^32 ✓
 *   hz=100 なら tval = 625,000 < 2^32 ✓
 *   実機(Pi 4)の CNTFRQ = 54,000,000 Hz でも同様に安全。
 */

#include <stdint.h>

/* アセンブリ文字列マクロ（可読性のため） */
#define CNTFRQ_EL0      "cntfrq_el0"
#define CNTP_CTL_EL0    "cntp_ctl_el0"
#define CNTP_TVAL_EL0   "cntp_tval_el0"
#define CNTKCTL_EL1     "cntkctl_el1"

/* CNTP_CTL_EL0 ビット定義 */
#define CTL_ENABLE      (1ULL << 0)
#define CTL_IMASK       (1ULL << 1)   /* 1 = 割込みマスク */
#define CTL_ISTATUS     (1ULL << 2)   /* RO: 1 = タイマ条件成立中 */

static uint64_t g_timer_freq;         /* 初期化時にキャッシュ */
static uint32_t g_timer_tval;         /* 1周期分のカウント値 */

void timer_init(unsigned int hz)
{
    /* タイマ周波数取得 */
    asm volatile("mrs %0, " CNTFRQ_EL0 : "=r"(g_timer_freq));

    /* CNTP_TVAL_EL0 は 32bit なので freq/hz ≤ 2^32 であること */
    /* QEMU virt: 62.5MHz / 1Hz = 62,500,000 (< 2^32=4,294,967,296) ✓ */
    if (hz == 0) { hz = 1; }
    g_timer_tval = (uint32_t)(g_timer_freq / (uint64_t)hz);

    /* EL0 から物理タイマカウンタ（CNTPCT）を読めるようにする
     * CNTKCTL_EL1[0] PL0PCTEN=1: EL0 physical counter access
     * CNTKCTL_EL1[1] PL0VCTEN=1: EL0 virtual counter access
     */
    {
        uint64_t v;
        asm volatile("mrs %0, " CNTKCTL_EL1 : "=r"(v));
        v |= (1ULL << 0) | (1ULL << 1);
        asm volatile("msr " CNTKCTL_EL1 ", %0" :: "r"(v));
    }

    /* タイマ停止（一旦クリア） */
    asm volatile("msr " CNTP_CTL_EL0 ", %0" :: "r"(0ULL));
    asm volatile("isb");

    /* TVAL 設定 */
    asm volatile("msr " CNTP_TVAL_EL0 ", %0" :: "r"((uint64_t)g_timer_tval));
    asm volatile("isb");

    /* ENABLE=1, IMASK=0（割込み有効） */
    asm volatile("msr " CNTP_CTL_EL0 ", %0" :: "r"(CTL_ENABLE));
    asm volatile("isb");
}

/* IRQ ハンドラから呼ばれる（irq_handler.c 経由） */
void timer_on_irq(void)
{
    extern void uart_puts(const char *);

    /* 先に次の周期を武装（CNTP_TVAL 書込みで ISTATUS がクリアされる）
     * uart_puts 中もカウントは進むため、tick ドリフトを抑える。
     */
    asm volatile("msr " CNTP_TVAL_EL0 ", %0" :: "r"((uint64_t)g_timer_tval));
    asm volatile("isb");

    uart_puts("tick\r\n");
}
