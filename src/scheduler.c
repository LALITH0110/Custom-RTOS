#include "rtos.h"

/* Per-priority FIFO ready queues */
static task_tcb_t *ready_head[NUM_PRIORITIES];
static task_tcb_t *ready_tail[NUM_PRIORITIES];

/* Idle task */
static task_tcb_t idle_tcb;

static void idle_entry(void *arg)
{
    (void)arg;
    while (1)
        __asm__ volatile ("wfi");
}

void scheduler_init(void)
{
    for (int i = 0; i < NUM_PRIORITIES; i++) {
        ready_head[i] = 0;
        ready_tail[i] = 0;
    }
}

void sched_ready(task_tcb_t *task)
{
    if (!task || task->state == TASK_DEAD)
        return;

    task->state = TASK_READY;
    task->next = 0;

    int p = task->priority;
    if (ready_tail[p]) {
        ready_tail[p]->next = task;
        ready_tail[p] = task;
    } else {
        ready_head[p] = task;
        ready_tail[p] = task;
    }
}

void sched_block(task_tcb_t *task)
{
    task->state = TASK_BLOCKED;
    /* Remove from ready queue if present */
    int p = task->priority;
    task_tcb_t **pp = &ready_head[p];
    while (*pp) {
        if (*pp == task) {
            *pp = task->next;
            if (ready_tail[p] == task)
                ready_tail[p] = 0;
            task->next = 0;
            break;
        }
        pp = &(*pp)->next;
    }
    /* Fix tail */
    if (!ready_head[p]) {
        ready_tail[p] = 0;
    } else {
        task_tcb_t *t = ready_head[p];
        while (t->next)
            t = t->next;
        ready_tail[p] = t;
    }
}

/*
 * Pick highest-priority ready task. Only updates current_task.
 * Actual context save/restore is handled by trap.S.
 *
 * Called from trap_handler (timer interrupt or ecall-yield).
 * trap.S has already saved current task's context to its stack
 * and stored sp in current_task->sp. After this function returns,
 * trap.S will load sp from (possibly new) current_task->sp and
 * restore that task's context.
 */
void schedule(void)
{
    /* Put current task back in ready queue if still runnable */
    if (current_task && current_task->state == TASK_RUNNING) {
        sched_ready(current_task);
    }

    /* Find highest priority non-empty queue */
    task_tcb_t *next = 0;
    for (int p = NUM_PRIORITIES - 1; p >= 0; p--) {
        if (ready_head[p]) {
            next = ready_head[p];
            ready_head[p] = next->next;
            if (!ready_head[p])
                ready_tail[p] = 0;
            next->next = 0;
            break;
        }
    }

    if (!next)
        next = &idle_tcb;

    current_task = next;
    current_task->state = TASK_RUNNING;
}

void sched_start(void)
{
    /* Create idle task (priority 0, lowest) */
    idle_tcb.id = 0xFF;
    idle_tcb.priority = 0;
    idle_tcb.base_priority = 0;
    idle_tcb.state = TASK_READY;
    idle_tcb.name = "idle";

    uint32_t *sp = &idle_tcb.stack[TASK_STACK_SIZE / 4];
    sp -= 32;
    for (int i = 0; i < 32; i++)
        sp[i] = 0;
    sp[30] = (uint32_t)idle_entry;    /* mepc */
    sp[31] = MSTATUS_MPP_M | MSTATUS_MPIE;  /* mstatus */
    idle_tcb.sp = (uint32_t)sp;

    uart_puts("[kernel] Scheduler starting\n");

    /* First schedule: pick a task, then do trap-return to start it */
    schedule();

    /*
     * Load current_task's trap frame and mret into it.
     * This is the initial boot into the first task.
     */
    __asm__ volatile (
        "la   t0, current_task\n"
        "lw   t1, 0(t0)\n"       /* t1 = current_task ptr */
        "lw   sp, 0(t1)\n"       /* sp = current_task->sp */

        /* Restore mepc, mstatus */
        "lw   t0, 120(sp)\n"
        "csrw mepc, t0\n"
        "lw   t0, 124(sp)\n"
        "csrw mstatus, t0\n"

        /* Restore GPRs */
        "lw   ra,  0(sp)\n"
        "lw   t0,  4(sp)\n"
        "lw   t1,  8(sp)\n"
        "lw   t2,  12(sp)\n"
        "lw   t3,  16(sp)\n"
        "lw   t4,  20(sp)\n"
        "lw   t5,  24(sp)\n"
        "lw   t6,  28(sp)\n"
        "lw   a0,  32(sp)\n"
        "lw   a1,  36(sp)\n"
        "lw   a2,  40(sp)\n"
        "lw   a3,  44(sp)\n"
        "lw   a4,  48(sp)\n"
        "lw   a5,  52(sp)\n"
        "lw   a6,  56(sp)\n"
        "lw   a7,  60(sp)\n"
        "lw   s0,  64(sp)\n"
        "lw   s1,  68(sp)\n"
        "lw   s2,  72(sp)\n"
        "lw   s3,  76(sp)\n"
        "lw   s4,  80(sp)\n"
        "lw   s5,  84(sp)\n"
        "lw   s6,  88(sp)\n"
        "lw   s7,  92(sp)\n"
        "lw   s8,  96(sp)\n"
        "lw   s9,  100(sp)\n"
        "lw   s10, 104(sp)\n"
        "lw   s11, 108(sp)\n"
        "lw   gp,  112(sp)\n"
        "lw   tp,  116(sp)\n"

        "addi sp, sp, 128\n"
        "mret\n"
    );
}
