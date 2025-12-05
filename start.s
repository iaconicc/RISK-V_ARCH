  .option norvc
    .section .text
    .globl _start

_start:
    # Setup stack pointer just below 2MB VGA buffer
    la sp, _stack_top

    # Set interrupt vector table base -> mtvec
    #la t0, __vectors_start
    #csrw mtvec, t0

    # Jump to main program
    call main

hang:
    j hang
