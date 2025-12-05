ENTRY(_start)

/* Entire memory is RAM */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x00000000, LENGTH = 4M
}

/* Interrupt vectors placed very early */
SECTIONS
{
    /* Interrupt vector section at 0x00000000 */
    .vectors 0x00000000 : {
        KEEP(*(.vectors))
    } > RAM

    /* Program text immediately after vectors */
    .text : {
        *(.text*)
        *(.rodata*)
    } > RAM

    .data : {
        *(.data*)
    } > RAM

    .bss : {
        *(.bss*)
        *(COMMON)
    } > RAM

    /* Stack should sit just below VGA framebuffer at 0x0020_0000 */
    _stack_top = 0x00200000;
}