.section .text
.globl trap_entry
.align 4
trap_entry:
    /* Save all 31 GPRs + mepc + mstatus on current stack */
    addi    sp, sp, -(32*4)     /* 32 slots: 31 regs + mepc + mstatus (but we save 34 words for alignment) */

    /* Actually: save trap_frame_t = 32 words (ra,t0-t6,a0-a7,s0-s11,gp,tp,mepc,mstatus) */
    /* trap_frame_t layout (see task.h):
       offset 0:  ra
       offset 4:  t0
       offset 8:  t1
       offset 12: t2
       offset 16: t3
       offset 20: t4
       offset 24: t5
       offset 28: t6
       offset 32: a0
       offset 36: a1
       offset 40: a2
       offset 44: a3
       offset 48: a4
       offset 52: a5
       offset 56: a6
       offset 60: a7
       offset 64: s0
       offset 68: s1
       offset 72: s2
       offset 76: s3
       offset 80: s4
       offset 84: s5
       offset 88: s6
       offset 92: s7
       offset 96: s8
       offset 100: s9
       offset 104: s10
       offset 108: s11
       offset 112: gp
       offset 116: tp
       offset 120: mepc
       offset 124: mstatus
    */

    sw      ra,  0(sp)
    sw      t0,  4(sp)
    sw      t1,  8(sp)
    sw      t2,  12(sp)
    sw      t3,  16(sp)
    sw      t4,  20(sp)
    sw      t5,  24(sp)
    sw      t6,  28(sp)
    sw      a0,  32(sp)
    sw      a1,  36(sp)
    sw      a2,  40(sp)
    sw      a3,  44(sp)
    sw      a4,  48(sp)
    sw      a5,  52(sp)
    sw      a6,  56(sp)
    sw      a7,  60(sp)
    sw      s0,  64(sp)
    sw      s1,  68(sp)
    sw      s2,  72(sp)
    sw      s3,  76(sp)
    sw      s4,  80(sp)
    sw      s5,  84(sp)
    sw      s6,  88(sp)
    sw      s7,  92(sp)
    sw      s8,  96(sp)
    sw      s9,  100(sp)
    sw      s10, 104(sp)
    sw      s11, 108(sp)
    sw      gp,  112(sp)
    sw      tp,  116(sp)

    csrr    t0, mepc
    sw      t0, 120(sp)
    csrr    t0, mstatus
    sw      t0, 124(sp)

    /* Save sp to current_task->sp (offset 0 of TCB) */
    la      t0, current_task
    lw      t1, 0(t0)          /* t1 = current_task pointer */
    beqz    t1, _no_save       /* Skip if no current task */
    sw      sp, 0(t1)          /* current_task->sp = sp */
_no_save:

    /* Pass frame pointer to C handler: a0 = sp */
    mv      a0, sp
    call    trap_handler

    /* After trap_handler, reload sp from current_task->sp (may have switched) */
    la      t0, current_task
    lw      t1, 0(t0)
    lw      sp, 0(t1)

    /* Restore mepc and mstatus */
    lw      t0, 120(sp)
    csrw    mepc, t0
    lw      t0, 124(sp)
    csrw    mstatus, t0

    /* Restore all GPRs */
    lw      ra,  0(sp)
    lw      t0,  4(sp)
    lw      t1,  8(sp)
    lw      t2,  12(sp)
    lw      t3,  16(sp)
    lw      t4,  20(sp)
    lw      t5,  24(sp)
    lw      t6,  28(sp)
    lw      a0,  32(sp)
    lw      a1,  36(sp)
    lw      a2,  40(sp)
    lw      a3,  44(sp)
    lw      a4,  48(sp)
    lw      a5,  52(sp)
    lw      a6,  56(sp)
    lw      a7,  60(sp)
    lw      s0,  64(sp)
    lw      s1,  68(sp)
    lw      s2,  72(sp)
    lw      s3,  76(sp)
    lw      s4,  80(sp)
    lw      s5,  84(sp)
    lw      s6,  88(sp)
    lw      s7,  92(sp)
    lw      s8,  96(sp)
    lw      s9,  100(sp)
    lw      s10, 104(sp)
    lw      s11, 108(sp)
    lw      gp,  112(sp)
    lw      tp,  116(sp)

    addi    sp, sp, (32*4)
    mret
