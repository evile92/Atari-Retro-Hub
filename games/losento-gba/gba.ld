OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(_start)

MEMORY {
    ROM   (rx)  : ORIGIN = 0x08000000, LENGTH = 32M
    IWRAM (rwx) : ORIGIN = 0x03000000, LENGTH = 32K
    EWRAM (rwx) : ORIGIN = 0x02000000, LENGTH = 256K
}

SECTIONS {
    .gba_header : ALIGN(4) {
        KEEP(*(.gba_header))
    } > ROM

    .text : ALIGN(4) {
        *(.text*)
        *(.glue_7)
        *(.glue_7t)
        . = ALIGN(4);
    } > ROM

    .rodata : ALIGN(4) {
        *(.rodata*)
        . = ALIGN(4);
    } > ROM

    __data_load = LOADADDR(.data);
    .data : ALIGN(4) {
        __data_start = .;
        *(.data*)
        . = ALIGN(4);
        __data_end = .;
    } > IWRAM AT> ROM

    .bss (NOLOAD) : ALIGN(4) {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > IWRAM

    /DISCARD/ : {
        *(.ARM.exidx*)
        *(.ARM.extab*)
        *(.comment)
        *(.note*)
    }
}
