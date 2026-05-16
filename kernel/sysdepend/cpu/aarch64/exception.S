/* kernel/sysdepend/cpu/aarch64/exception.S
 * AArch64 VBAR_EL1 ベクタテーブル（完全 16 エントリ版）
 *
 * 修正点（仕様書 v0.3 比）:
 *   - 前方参照 .fill を廃止し .org で各エントリを厳密に配置
 *   - SP_EL0 グループ（0x000–0x1FF）は全エントリ spin（カーネルは SP_EL1 使用）
 *   - カーネル内例外は SP_ELx グループ（0x200–0x3FF）へ配置
 *   - 下位EL AArch64 グループ（0x400–0x5FF）に EL0 syscall/IRQ を配置
 *   - irq_handler は C で実装（irq_handler.c 参照）
 *
 * AArch64 VBAR 構造（各エントリ 128 バイト = 0x80）:
 *   0x000  Current EL, SP_EL0, Synchronous
 *   0x080  Current EL, SP_EL0, IRQ
 *   0x100  Current EL, SP_EL0, FIQ
 *   0x180  Current EL, SP_EL0, SError
 *   0x200  Current EL, SP_ELx, Synchronous  ← カーネル同期例外
 *   0x280  Current EL, SP_ELx, IRQ          ← タイマ割込み
 *   0x300  Current EL, SP_ELx, FIQ
 *   0x380  Current EL, SP_ELx, SError
 *   0x400  Lower EL, AArch64, Synchronous   ← syscall (M5)
 *   0x480  Lower EL, AArch64, IRQ
 *   0x500  Lower EL, AArch64, FIQ
 *   0x580  Lower EL, AArch64, SError
 *   0x600  Lower EL, AArch32, Synchronous   (AArch32 不採用: D3)
 *   0x680  Lower EL, AArch32, IRQ
 *   0x700  Lower EL, AArch32, FIQ
 *   0x780  Lower EL, AArch32, SError
 */

.section .text.vectors, "ax", %progbits
.balign 2048                        /* VBAR は 2KB アライン必須 */
.global vectors
vectors:

/* ---- SP_EL0 グループ（EL1 では SP_EL1 使用のため通常ここには来ない） ---- */
.org vectors + 0x000
    b       .Lel1_sp0_sync          /* spin */
.org vectors + 0x080
    b       .Lel1_sp0_irq
.org vectors + 0x100
    b       .Lel1_sp0_fiq
.org vectors + 0x180
    b       .Lel1_sp0_serr

/* ---- SP_ELx グループ（カーネル内例外：SPSel=1 で使用） ---- */
.org vectors + 0x200
    b       .Lel1_sync              /* カーネル同期例外（未実装時 UART + spin） */
.org vectors + 0x280
    b       .Lel1_irq               /* タイマ割込み（GICv2 → timer_on_irq） */
.org vectors + 0x300
    b       .Lel1_fiq
.org vectors + 0x380
    b       .Lel1_serr

/* ---- 下位EL AArch64 グループ（EL0 からの例外） ---- */
.org vectors + 0x400
    b       .Lel0_sync              /* syscall / EL0 例外（M5 で実装） */
.org vectors + 0x480
    b       .Lel0_irq
.org vectors + 0x500
    b       .Lel0_fiq
.org vectors + 0x580
    b       .Lel0_serr

/* ---- 下位EL AArch32 グループ（D3: AArch32 不採用） ---- */
.org vectors + 0x600
    b       .Lel0_aarch32_sync
.org vectors + 0x680
    b       .Lel0_aarch32_irq
.org vectors + 0x700
    b       .Lel0_aarch32_fiq
.org vectors + 0x780
    b       .Lel0_aarch32_serr

/* ---- ベクタテーブル末尾（0x800 = 2KB） ---- */
.org vectors + 0x800

/* ================================================================
 * ハンドラ実装
 * ================================================================ */

/* --- SP_EL0 グループ（通常来ないが安全のため UART + spin） --- */
.Lel1_sp0_sync:
.Lel1_sp0_irq:
.Lel1_sp0_fiq:
.Lel1_sp0_serr:
    b       .                       /* spin（デバッグ: UART 追加可） */

/* --- EL1 同期例外（カーネルバグ検出） --- */
.extern tmp_dispatch_stack

.Lel1_sync:
    /* UART 'E' (no stack) — then panic on fixed tmp_dispatch_stack */
    movz    x0, #0x0900, lsl #16
    mov     w1, #0x45
1:  ldr     w2, [x0, #24]
    tbnz    w2, #5, 1b
    str     w1, [x0]
    adr     x10, tmp_dispatch_stack + 4096
    mov     sp, x10
    stp     x29, x30, [sp, #-16]!
    mrs     x0, esr_el1
    mrs     x1, elr_el1
    mrs     x2, far_el1
    bl      kernel_sync_exception_handler
2:  wfi
    b       2b

/* --- EL1 IRQ ハンドラ（タイマ・GICv2 → C） ---
 *
 * 保存レジスタ: x0–x18, x29, x30, ELR_EL1, SPSR_EL1
 * コンテキストスイッチは行わない（割込み内 C 呼び出しのみ）
 * IRQ ネストは不可（DAIF マスク中）
 */
.Lel1_irq:
    /* 揮発レジスタ保存（呼び出し規約: x0–x18 caller-saved） */
    stp     x0,  x1,  [sp, #-16]!
    stp     x2,  x3,  [sp, #-16]!
    stp     x4,  x5,  [sp, #-16]!
    stp     x6,  x7,  [sp, #-16]!
    stp     x8,  x9,  [sp, #-16]!
    stp     x10, x11, [sp, #-16]!
    stp     x12, x13, [sp, #-16]!
    stp     x14, x15, [sp, #-16]!
    stp     x16, x17, [sp, #-16]!
    stp     x18, x19, [sp, #-16]!
    stp     x29, x30, [sp, #-16]!
    /* ELR / SPSR 保存（eret 復帰用） */
    mrs     x0, elr_el1
    mrs     x1, spsr_el1
    stp     x0, x1,   [sp, #-16]!

    bl      irq_handler             /* irq_handler.c: gic_ack → dispatch → gic_eoi */

    /* ELR / SPSR 復元 */
    ldp     x0, x1,   [sp], #16
    msr     elr_el1, x0
    msr     spsr_el1, x1
    ldp     x29, x30, [sp], #16
    ldp     x18, x19, [sp], #16
    ldp     x16, x17, [sp], #16
    ldp     x14, x15, [sp], #16
    ldp     x12, x13, [sp], #16
    ldp     x10, x11, [sp], #16
    ldp     x8,  x9,  [sp], #16
    ldp     x6,  x7,  [sp], #16
    ldp     x4,  x5,  [sp], #16
    ldp     x2,  x3,  [sp], #16
    ldp     x0,  x1,  [sp], #16
    eret

/* --- EL1 FIQ / SError（spin） --- */
.Lel1_fiq:
.Lel1_serr:
    b       .

/* --- EL0 AArch64 同期例外（SVC / ユーザ fault） --- */
.Lel0_sync:
    stp     x29, x30, [sp, #-16]!
    stp     x0,  x1,  [sp, #-16]!
    stp     x2,  x3,  [sp, #-16]!
    mrs     x4, esr_el1
    ubfx    x5, x4, #26, #6
    cmp     x5, #0x15               /* EC_SVC64 */
    b.ne    .Lel0_fault
    and     x0, x4, #0xFFFF         /* syscall 番号 (ISS) */
    bl      knl_syscall_handler
    ldp     x2,  x3,  [sp], #16
    ldp     x0,  x1,  [sp], #16
    ldp     x29, x30, [sp], #16
    eret

.Lel0_fault:
    mrs     x0, esr_el1
    mrs     x1, elr_el1
    mrs     x2, far_el1
    bl      kernel_el0_fault_handler
    b       .

.Lel0_irq:
.Lel0_fiq:
.Lel0_serr:
    b       .

/* --- AArch32 不採用（spin） --- */
.Lel0_aarch32_sync:
.Lel0_aarch32_irq:
.Lel0_aarch32_fiq:
.Lel0_aarch32_serr:
    b       .

/* ================================================================
 * vbar_setup: cpu_init.c から呼ぶ
 * ================================================================ */
.global vbar_setup
vbar_setup:
    adr     x0, vectors
    msr     vbar_el1, x0
    isb
    ret
