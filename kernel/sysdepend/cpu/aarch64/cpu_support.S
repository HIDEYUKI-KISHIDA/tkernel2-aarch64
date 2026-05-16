#include "cpu_attr.h"

/* kernel/sysdepend/cpu/aarch64/cpu_support.S
 * M3: コンテキストスイッチ knl_dispatch
 *
 * コンテキストフレームレイアウト（288バイト, cpu_attr.h と一致）:
 *   実サイズ: x0–x30(31) + SP_EL1(1) + ELR_EL1(1) + SPSR_EL1(1) = 34 reg × 8 = 272
 *   + padding 16 bytes → 288 bytes (18 × 16B ペア)
 *
 *   なぜ SP_EL1 が必要か:
 *     knl_dispatch はカーネルスタックを切り替えるため、
 *     SP_EL1（= 現在の sp）を TCB に保存し、次タスクの SP_EL1 を復元する。
 *     SP_EL0 は EL0 ユーザタスク用（M5 以降で追加予定）。
 *
 * 呼び出し規約:
 *   void knl_dispatch(TCB **cur_tcb, TCB **nxt_tcb)
 *     x0 = &curtask->tskctxb.sp  (保存先ポインタ)
 *     x1 = &nexttask->tskctxb.sp (復元元ポインタ)
 *
 * 保存対象:
 *   AArch64 ABI callee-saved: x19–x28, x29(fp), x30(lr)
 *   + 追加: ELR_EL1, SPSR_EL1, SP_EL1（カーネルコンテキスト用）
 *   x0–x18 は呼び出し元が保存済み（caller-saved）なので不要
 *
 * ※ FP/SIMD レジスタ（v0–v31）は M3 では非保存（FPEN=01, EL0 トラップ中）
 *    EL1 タスクが SIMD を使う場合は別途 lazy save/restore を実装すること
 */

.section .text, "ax", %progbits
.global knl_dispatch
knl_dispatch:
    /* x0 = &cur->tskctxb.ssp (NULL = restore only), x1 = &next->tskctxb.ssp */
    msr     daifset, #0x3

    cbz     x0, .Lknl_restore_only

    sub     sp, sp, #288

    stp     x19, x20, [sp, #0]
    stp     x21, x22, [sp, #16]
    stp     x23, x24, [sp, #32]
    stp     x25, x26, [sp, #48]
    stp     x27, x28, [sp, #64]
    stp     x29, x30, [sp, #80]

    /* EL1 HLNG tasks resume with ret (x30); stash lr + SPSR in frame */
    mov     x2, x30
    mrs     x3, spsr_el1
    stp     x2, x3, [sp, #96]

    add     x2, sp, #288
    str     x2, [sp, #TK2_CTX_SP_KSP]

    mov     x2, sp
    str     x2, [x0]

.Lknl_restore_only:
    ldr     x2, [x1]
    mov     sp, x2

    ldp     x19, x20, [sp, #0]
    ldp     x21, x22, [sp, #16]
    ldp     x23, x24, [sp, #32]
    ldp     x25, x26, [sp, #48]
    ldp     x27, x28, [sp, #64]
    ldp     x29, x30, [sp, #80]
    ldp     x2, x3, [sp, #96]
    msr     spsr_el1, x3

    add     sp, sp, #288

    msr     daifclr, #0x3
    ret


/* ================================================================
 * knl_task_start_frame: 新規タスクの初期コンテキストをスタックに構築
 *
 * void knl_task_start_frame(void *stack_top, void (*task_func)(void))
 *   x0 = スタックトップアドレス（knl_kernel_stack_top 等）
 *   x1 = タスク関数ポインタ
 *
 * knl_dispatch で最初に復元したとき task_func が呼ばれるようにフレームを作る
 * ================================================================ */
.global knl_task_start_frame
knl_task_start_frame:
    sub     x0, x0, #288

    /* 全ゼロクリア */
    mov     x2, #0
    mov     x3, #36                  /* 288/8 = 36 ワード */
.Lframe_zero:
    str     xzr, [x0, x2, lsl #3]
    add     x2, x2, #1
    cmp     x2, x3
    b.lo    .Lframe_zero

    /* fp=0, lr=task_func（knl_dispatch 復帰時 ldp x29,x30,[sp,#80] → ret） */
    stp     xzr, x1, [x0, #TK2_CTX_X29]

    /* SP_EL1 = x0 + 288（フレーム構築後のスタックトップ） */
    add     x2, x0, #288
    str     x2, [x0, #TK2_CTX_SP_KSP]

    ret                             /* x0 = フレーム先頭（TCB.sp に保存） */
