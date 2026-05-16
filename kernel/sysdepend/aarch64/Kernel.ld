/* kernel/sysdepend/aarch64/Kernel.ld — D10: load 0x40080000 */

OUTPUT_ARCH(aarch64)

ENTRY(_start)

MEMORY {
    RAM (rwx) : ORIGIN = 0x40080000, LENGTH = 128M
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
