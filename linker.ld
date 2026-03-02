OUTPUT_ARCH("riscv")
ENTRY(_start)

MEMORY
{
    RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

SECTIONS
{
    . = 0x80000000;

    .text.boot : {
        *(.text.boot)
    } > RAM

    .text : {
        *(.text .text.*)
    } > RAM

    .rodata : {
        *(.rodata .rodata.*)
    } > RAM

    .data : {
        *(.data .data.*)
    } > RAM

    . = ALIGN(16);
    _bss_start = .;
    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    } > RAM
    . = ALIGN(16);
    _bss_end = .;

    . = ALIGN(16);
    _heap_start = .;
    . = . + 64K;
    _heap_end = .;

    . = ALIGN(16);
    _stack_end = .;
    . = . + 16K;
    _stack_top = .;

    _kernel_end = .;
}
