/* Pi 4 / QEMU raspi4b — firmware-style load @ 0x80000 */

OUTPUT_ARCH(aarch64)

ENTRY(_start)

MEMORY {
    RAM (rwx) : ORIGIN = 0x00080000, LENGTH = 128M
}

SECTIONS {
    . = ORIGIN(RAM);
    .text.boot : { *(.text.boot) } > RAM

    .text : {
        *(.text.vectors)
        *(.text*)
    } > RAM

    .rodata : { *(.rodata*) } > RAM

    .data : { *(.data*) } > RAM

    .bss (NOLOAD) : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        __bss_end = .;
    } > RAM

    .mmu_bss (NOLOAD) : ALIGN(4096) {
        __mmu_tables_start = .;
        *(.mmu_bss)
        . = ALIGN(4096);
        __mmu_tables_end = .;
    } > RAM

    .stack (NOLOAD) : ALIGN(16) {
        knl_kernel_stack_bottom = .;
        . += 16384;
        knl_kernel_stack_top = .;
    } > RAM
}
