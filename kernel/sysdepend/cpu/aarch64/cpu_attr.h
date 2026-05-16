/* kernel/sysdepend/cpu/aarch64/cpu_attr.h
 * AArch64 タスクコンテキストフレーム定義
 *
 * サイズ計算（仕様書 v0.3 §9.8 の修正版）:
 *   保存レジスタ一覧:
 *     x19–x28  (10個, callee-saved)
 *     x29 fp   ( 1個)
 *     x30 lr   ( 1個)
 *     ELR_EL1  ( 1個)
 *     SPSR_EL1 ( 1個)
 *     SP_EL1   ( 1個)  ← 仕様書では SP_EL0 としていたが M3 では SP_EL1
 *     padding  ( 1個)  ← 16B アライン確保
 *   合計: 16 reg × 8 = 128... ではなく実際の保存数:
 *
 *   実配置（stp ペアで 16B ずつ）:
 *     [  0] x19, x20
 *     [ 16] x21, x22
 *     [ 32] x23, x24
 *     [ 48] x25, x26
 *     [ 64] x27, x28
 *     [ 80] x29(fp), x30(lr)
 *     [ 96] ELR_EL1, SPSR_EL1
 *     [112] SP_EL1, (padding)
 *     [128...287] 将来拡張用 / FP レジスタ領域 (v8–v15: 8×16=128 bytes)
 *
 *   総計: 288 バイト
 *
 * なぜ 288 か:
 *   - 現在の必要最小 = 8 ペア × 16 = 128 bytes
 *   - FP lazy save 領域 (v8–v15 = callee-saved SIMD) = 128 bytes
 *   - M3 では FP 未使用だが将来の互換性のため予約
 *   = 128 + 128 + 32(余裕) → 16B アライン → 288
 *
 * ※ 仕様書 v0.3 の「34×8=272→288」は計算根拠が不正確だが
 *    288 という結論値は FP 予約を含めると妥当。
 */

#ifndef CPU_ATTR_H
#define CPU_ATTR_H

#ifndef __ASSEMBLER__
#include <stdint.h>
#endif

/* ---- コンテキストフレームサイズ ---- */
#define TK2_CTX_SIZE      288        /* 16B アライン */

/* ---- フレーム内オフセット（cpu_support.S と一致させること） ---- */
#define TK2_CTX_X19        0
#define TK2_CTX_X20        8
#define TK2_CTX_X21       16
#define TK2_CTX_X22       24
#define TK2_CTX_X23       32
#define TK2_CTX_X24       40
#define TK2_CTX_X25       48
#define TK2_CTX_X26       56
#define TK2_CTX_X27       64
#define TK2_CTX_X28       72
#define TK2_CTX_X29       80        /* frame pointer */
#define TK2_CTX_X30       88        /* link register (lr) */
#define TK2_CTX_ELR      96        /* ELR_EL1 */
#define TK2_CTX_SPSR    104        /* SPSR_EL1 */
#define TK2_CTX_SP_KSP  112        /* カーネル SP 先端 (frame+288)。M3 は TCB.sp が主 */
/* [120..159] padding / 将来予約 */
/* [160..287] FP レジスタ予約 (v8–v15 × 16 bytes = 128 bytes) */

#ifndef __ASSEMBLER__
/* ---- タスクコンテキストブロック（TCB に埋め込む） ---- */
typedef struct {
    uint64_t sp;                     /* knl_dispatch が保存する SP 値 */
} TSKCTXB;
#endif

/* ---- 初期 SPSR: EL1h, DAIF すべてマスク解除（タスク実行中は割込み許可） ---- */
/* EL1h = 0x5, DAIF = 0 (許可) → SPSR = 0x5 */
/* 注意: 割込み許可は vbar_setup 後でのみ有効。M2 未満では 0x3C5 を使う。 */
#define TK2_INITIAL_SPSR_EL1H_IRQ_ENABLED  0x00000005UL
#define TK2_INITIAL_SPSR_EL1H_IRQ_MASKED   0x000003C5UL

#endif /* CPU_ATTR_H */
