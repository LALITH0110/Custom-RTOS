.section .text
.globl context_switch

/*
 * context_switch(task_tcb_t *old, task_tcb_t *new_task)
 * a0 = old task TCB, a1 = new task TCB
 * TCB offset 0 = sp
 *
 * Saves callee-saved registers (ra, s0-s11) on old stack,
 * stores sp to old->sp, loads sp from new->sp, restores regs.
 */
context_switch:
    /* Save callee-saved regs on old task stack */
    addi    sp, sp, -60
    sw      ra,  0(sp)
    sw      s0,  4(sp)
    sw      s1,  8(sp)
    sw      s2,  12(sp)
    sw      s3,  16(sp)
    sw      s4,  20(sp)
    sw      s5,  24(sp)
    sw      s6,  28(sp)
    sw      s7,  32(sp)
    sw      s8,  36(sp)
    sw      s9,  40(sp)
    sw      s10, 44(sp)
    sw      s11, 48(sp)

    csrr    t0, mepc
    sw      t0,  52(sp)
    csrr    t0, mstatus
    sw      t0,  56(sp)

    /* Store sp to old TCB */
    sw      sp, 0(a0)

    /* Load sp from new TCB */
    lw      sp, 0(a1)

    /* Restore callee-saved regs from new task stack */
    lw      t0,  52(sp)
    csrw    mepc, t0
    lw      t0,  56(sp)
    csrw    mstatus, t0

    lw      ra,  0(sp)
    lw      s0,  4(sp)
    lw      s1,  8(sp)
    lw      s2,  12(sp)
    lw      s3,  16(sp)
    lw      s4,  20(sp)
    lw      s5,  24(sp)
    lw      s6,  28(sp)
    lw      s7,  32(sp)
    lw      s8,  36(sp)
    lw      s9,  40(sp)
    lw      s10, 44(sp)
    lw      s11, 48(sp)

    addi    sp, sp, 60
    ret
