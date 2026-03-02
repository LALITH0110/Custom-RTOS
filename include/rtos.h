#ifndef RTOS_H
#define RTOS_H

#include <stdint.h>
#include "platform.h"
#include "csr.h"
#include "task.h"
#include "mutex.h"
#include "semaphore.h"
#include "queue.h"
#include "pmp.h"

/* UART */
void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_hex(uint32_t val);
void uart_put_dec(uint32_t val);

/* Timer */
void timer_init(void);
void timer_reload(void);

/* Scheduler */
void scheduler_init(void);
void schedule(void);
void sched_ready(task_tcb_t *task);
void sched_block(task_tcb_t *task);
void sched_start(void);

/* Syscall */
void syscall_handler(trap_frame_t *frame);

/* PMP */
void pmp_init(void);
void pmp_configure_task(task_tcb_t *task);

/* Context switch (assembly) */
void context_switch(task_tcb_t *old, task_tcb_t *new_task);

/* Critical section helpers */
static inline uint32_t critical_enter(void)
{
    uint32_t mstatus = csr_read(mstatus);
    csr_clear(mstatus, MSTATUS_MIE);
    return mstatus;
}

static inline void critical_exit(uint32_t saved)
{
    if (saved & MSTATUS_MIE)
        csr_set(mstatus, MSTATUS_MIE);
}

/* Tick counter */
extern volatile uint32_t tick_count;

#endif /* RTOS_H */
