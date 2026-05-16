/* M5b T-Kernel dispatcher — 288-byte frame (cpu_attr.h / cpu_support.S と同一) */

#define _in_asm_source_

#include "offset.h"
#include "cpu_attr.h"

#define FRAME_SIZE  TK2_CTX_SIZE

.section .text

.global dispatch_to_schedtsk
.global dispatch_entry
.global dispatch_saved_ctxtsk
.global _tk_ret_int
.global timer_handler_startup
.global knl_task_start_frame_tk

knl_task_start_frame_tk:
    /* x0 = isstack (already sstack+sstksz-RESERVE); do not subtract FRAME_SIZE */
    mov     x2, #0
    mov     x3, #36
.Lframe_zero:
    str     xzr, [x0, x2, lsl #3]
    add     x2, x2, #1
    cmp     x2, x3
    b.lo    .Lframe_zero
    /* HLNG cooperative dispatch: resume with ret (x30 = task entry) */
    mov     x2, #TK2_INITIAL_SPSR_EL1H_IRQ_ENABLED
    stp     xzr, x1, [x0, #TK2_CTX_X29]
    stp     x1, x2, [x0, #TK2_CTX_ELR]      /* [+96]=entry (same as x30 at +88) */
    add     x2, x0, #FRAME_SIZE
    str     x2, [x0, #TK2_CTX_SP_KSP]
    ret

dispatch_entry:
    msr     daifset, #0x3
    ldr     x4, =ctxtsk
    ldr     x8, [x4]
    cbz     x8, .Ldispatch_loop
    /* Only when saving a real outgoing task (ctxtsk != NULL) */
    ldr     x11, =dispatch_disabled
    str     wzr, [x11]

    sub     sp, sp, #FRAME_SIZE
    stp     x19, x20, [sp, #TK2_CTX_X19]
    stp     x21, x22, [sp, #TK2_CTX_X21]
    stp     x23, x24, [sp, #TK2_CTX_X23]
    stp     x25, x26, [sp, #TK2_CTX_X25]
    stp     x27, x28, [sp, #TK2_CTX_X27]
    stp     x29, x30, [sp, #TK2_CTX_X29]
    mov     x2, x30
    mrs     x3, spsr_el1
    stp     x2, x3, [sp, #TK2_CTX_ELR]
    add     x2, sp, #FRAME_SIZE
    str     x2, [sp, #TK2_CTX_SP_KSP]
    add     x9, x8, #TCB_tskctxb
    mov     x10, sp
    str     x10, [x9, #CTXB_ssp]
    mov     x14, x8
    str     xzr, [x4]
    mov     x0, x14
    bl      dispatch_saved_ctxtsk

.Ldispatch_loop:
    msr     daifset, #0x3
    ldr     x5, =schedtsk
    ldr     x8, [x5]
    cbz     x8, .Ldispatch_wait
    ldr     x4, =ctxtsk
    str     x8, [x4]
    add     x0, x8, #TCB_tskctxb
    ldr     x2, [x0, #CTXB_ssp]
    cbz     x2, .Ldispatch_badssp
    mov     sp, x2
    ldr     x12, [sp, #TK2_CTX_SP_KSP]
    add     x13, sp, #FRAME_SIZE
    cmp     x12, x13
    b.eq    .Ldispatch_sp_ok
    b       .Ldispatch_badssp
.Ldispatch_sp_ok:
    ldp     x29, x30, [sp, #TK2_CTX_X29]
    ldr     x14, [sp, #TK2_CTX_ELR]
    cmp     x14, #0x1000
    csel    x30, x30, x14, hi               /* saved ctx: use [+96]; dormant: use [+88] */
    cmp     x30, #0x1000
    b.lo    .Ldispatch_badssp
.Ldispatch_frame_ok:
    ldp     x14, x3, [sp, #TK2_CTX_ELR]
    ldr     x17, =m5b_last_ssp
    mov     x2, sp
    str     x2, [x17]
    ldr     x17, =m5b_last_x30
    str     x30, [x17]
    ldr     x17, =m5b_last_elr_slot
    str     x14, [x17]
    ldr     x17, =m5b_last_spsr
    str     x3, [x17]
    /* trace 'r' without bl (must not clobber x30 before ret) */
    ldr     x16, =m5b_trace_idx
    ldr     w17, [x16]
    cmp     w17, #63
    b.hi    1f
    ldr     x18, =m5b_trace_ring
    mov     w19, #0x72
    strb    w19, [x18, x17]
    add     w17, w17, #1
    str     w17, [x16]
1:
    msr     spsr_el1, x3
    ldp     x27, x28, [sp, #TK2_CTX_X27]
    ldp     x25, x26, [sp, #TK2_CTX_X25]
    ldp     x23, x24, [sp, #TK2_CTX_X23]
    ldp     x21, x22, [sp, #TK2_CTX_X21]
    ldp     x19, x20, [sp, #TK2_CTX_X19]
    add     sp, sp, #FRAME_SIZE
    /* dispatch_disabled stays set until dispatch_entry; IRQ ok for timer */
    msr     daifclr, #0x3
    ret

.Ldispatch_badssp:
    ldr     x11, =m5b_badssp_reported
    ldr     w12, [x11]
    cbnz    w12, .Ldispatch_wait
    mov     w12, #1
    str     w12, [x11]
    movz    x0, #0x0900, lsl #16
    mov     w1, #0x53
2:  ldr     w3, [x0, #24]
    tbnz    w3, #5, 2b
    str     w1, [x0]
    b       .Ldispatch_wait

.Ldispatch_wait:
    wfi
    b       .Ldispatch_loop

dispatch_to_schedtsk:
    adr     x10, tmp_dispatch_stack + 4096
    mov     sp, x10
    ldr     x11, =dispatch_disabled
    mov     w0, #2
    str     w0, [x11]
    ldr     x4, =ctxtsk
    str     xzr, [x4]
    ldr     x11, =g_sc_area
    str     wzr, [x11, #4]
    b       .Ldispatch_loop

_tk_ret_int:
    b       dispatch_entry

timer_handler_startup:
    stp     x29, x30, [sp, #-16]!
    bl      timer_handler
    ldp     x29, x30, [sp], #16
    ret

.section .bss
.align 12
.global tmp_dispatch_stack
tmp_dispatch_stack:
    .space 4096

.global m5b_badssp_reported
m5b_badssp_reported:
    .space 4
