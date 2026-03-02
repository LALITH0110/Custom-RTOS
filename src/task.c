#include "rtos.h"
#include <string.h>

task_tcb_t  tasks[MAX_TASKS];
task_tcb_t *current_task = 0;
int         task_count = 0;

void task_init(void)
{
    memset(tasks, 0, sizeof(tasks));
    task_count = 0;
    current_task = 0;
}

int task_create(const char *name, void (*entry)(void *), void *arg, uint8_t priority)
{
    if (task_count >= MAX_TASKS)
        return -1;
    if (priority >= NUM_PRIORITIES)
        priority = NUM_PRIORITIES - 1;

    task_tcb_t *t = &tasks[task_count];
    t->id = task_count;
    t->priority = priority;
    t->base_priority = priority;
    t->state = TASK_READY;
    t->name = name;
    t->next = 0;

    /* Set up stack: top of stack array */
    uint32_t *sp = &t->stack[TASK_STACK_SIZE / 4];

    /*
     * Build a fake trap frame (32 words) so that trap.S restore path
     * will start the task at entry(arg).
     *
     * Trap frame layout (offsets in bytes):
     *   0:  ra    4:  t0    8:  t1   12:  t2   16:  t3   20:  t4
     *  24:  t5   28:  t6   32:  a0   36:  a1   40:  a2   44:  a3
     *  48:  a4   52:  a5   56:  a6   60:  a7   64:  s0   68:  s1
     *  72:  s2   76:  s3   80:  s4   84:  s5   88:  s6   92:  s7
     *  96:  s8  100:  s9  104: s10  108: s11  112:  gp  116:  tp
     * 120: mepc 124: mstatus
     */
    sp -= 32;

    for (int i = 0; i < 32; i++)
        sp[i] = 0;

    sp[30] = (uint32_t)entry;                   /* mepc = entry point */
    sp[31] = MSTATUS_MPP_M | MSTATUS_MPIE;     /* mstatus: M-mode, enable irq after mret */
    sp[8]  = (uint32_t)arg;                     /* a0 = arg */
    sp[0]  = (uint32_t)task_exit;               /* ra = task_exit */

    t->sp = (uint32_t)sp;

    sched_ready(t);
    task_count++;
    return t->id;
}

/*
 * Cooperative yield: trigger ecall which goes through trap.S
 * for uniform context save/restore.
 */
void task_yield(void)
{
    register int a7 __asm__("a7") = SYS_YIELD;
    __asm__ volatile ("ecall" :: "r"(a7));
}

void task_exit(void)
{
    uint32_t saved = critical_enter();
    if (current_task) {
        current_task->state = TASK_DEAD;
        uart_puts("[kernel] Task '");
        uart_puts(current_task->name);
        uart_puts("' exited\n");
    }
    critical_exit(saved);

    /* Trigger reschedule through trap path */
    __asm__ volatile ("ecall");

    while (1)
        __asm__ volatile ("wfi");
}
