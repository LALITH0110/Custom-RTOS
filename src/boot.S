.section .text.boot
.globl _start
_start:
    /* Park non-zero harts */
    csrr    t0, mhartid
    bnez    t0, _park

    /* Set up stack pointer */
    la      sp, _stack_top

    /* Zero BSS */
    la      t0, _bss_start
    la      t1, _bss_end
_bss_loop:
    bge     t0, t1, _bss_done
    sw      zero, 0(t0)
    addi    t0, t0, 4
    j       _bss_loop
_bss_done:

    /* Jump to C main */
    call    main

    /* If main returns, park */
_park:
    wfi
    j       _park
