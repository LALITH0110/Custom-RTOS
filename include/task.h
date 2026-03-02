#ifndef TASK_H
#define TASK_H

#include <stdint.h>
#include "platform.h"

typedef enum {
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_DEAD
} task_state_t;

typedef struct task_tcb {
    uint32_t        sp;           /* Offset 0: stack pointer -- context_switch relies on this */
    uint32_t        id;
    uint8_t         priority;     /* Current (possibly boosted) priority */
    uint8_t         base_priority;
    task_state_t    state;
    const char     *name;
    uint32_t        stack[TASK_STACK_SIZE / 4] __attribute__((aligned(16)));
    struct task_tcb *next;        /* Ready/wait queue link */
} task_tcb_t;

/* Trap frame pushed by trap.S on interrupt/exception */
typedef struct {
    uint32_t ra;
    uint32_t t0, t1, t2, t3, t4, t5, t6;
    uint32_t a0, a1, a2, a3, a4, a5, a6, a7;
    uint32_t s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11;
    uint32_t gp, tp;
    uint32_t mepc;
    uint32_t mstatus;
} trap_frame_t;

/* Context frame pushed by context_switch (callee-saved only) */
typedef struct {
    uint32_t ra;
    uint32_t s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11;
    uint32_t mepc;
    uint32_t mstatus;
} context_frame_t;

void task_init(void);
int  task_create(const char *name, void (*entry)(void *), void *arg, uint8_t priority);
void task_yield(void);
void task_exit(void);

extern task_tcb_t *current_task;
extern task_tcb_t  tasks[MAX_TASKS];
extern int         task_count;

#endif /* TASK_H */
