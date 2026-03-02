#ifndef CSR_H
#define CSR_H

#include <stdint.h>

/* CSR read */
#define csr_read(csr) ({                        \
    uint32_t __val;                             \
    __asm__ volatile ("csrr %0, " #csr          \
                      : "=r"(__val));            \
    __val;                                      \
})

/* CSR write */
#define csr_write(csr, val) ({                  \
    uint32_t __val = (uint32_t)(val);           \
    __asm__ volatile ("csrw " #csr ", %0"       \
                      :: "r"(__val));            \
})

/* CSR set bits */
#define csr_set(csr, val) ({                    \
    uint32_t __val = (uint32_t)(val);           \
    __asm__ volatile ("csrs " #csr ", %0"       \
                      :: "r"(__val));            \
})

/* CSR clear bits */
#define csr_clear(csr, val) ({                  \
    uint32_t __val = (uint32_t)(val);           \
    __asm__ volatile ("csrc " #csr ", %0"       \
                      :: "r"(__val));            \
})

/* mstatus bits */
#define MSTATUS_MIE     (1 << 3)
#define MSTATUS_MPIE    (1 << 7)
#define MSTATUS_MPP_M   (3 << 11)
#define MSTATUS_MPP_U   (0 << 11)

/* mie bits */
#define MIE_MSIE        (1 << 3)   /* Software interrupt */
#define MIE_MTIE        (1 << 7)   /* Timer interrupt */
#define MIE_MEIE        (1 << 11)  /* External interrupt */

/* mcause values */
#define MCAUSE_INSTR_MISALIGN  0
#define MCAUSE_INSTR_FAULT     1
#define MCAUSE_ILLEGAL_INSTR   2
#define MCAUSE_BREAKPOINT      3
#define MCAUSE_LOAD_MISALIGN   4
#define MCAUSE_LOAD_FAULT      5
#define MCAUSE_STORE_MISALIGN  6
#define MCAUSE_STORE_FAULT     7
#define MCAUSE_ECALL_U         8
#define MCAUSE_ECALL_M         11

#define MCAUSE_IS_INTERRUPT(c) ((c) & 0x80000000)
#define MCAUSE_CODE(c)         ((c) & 0x7FFFFFFF)

#define IRQ_M_SOFT      3
#define IRQ_M_TIMER     7
#define IRQ_M_EXT       11

#endif /* CSR_H */
