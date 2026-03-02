#include "rtos.h"

void mutex_init(mutex_t *m)
{
    m->locked = 0;
    m->owner = 0;
    m->wait_queue = 0;
}

static void waitq_insert(task_tcb_t **head, task_tcb_t *task)
{
    task->next = 0;
    if (!*head || task->priority > (*head)->priority) {
        task->next = *head;
        *head = task;
        return;
    }
    task_tcb_t *cur = *head;
    while (cur->next && cur->next->priority >= task->priority)
        cur = cur->next;
    task->next = cur->next;
    cur->next = task;
}

static task_tcb_t *waitq_pop(task_tcb_t **head)
{
    if (!*head)
        return 0;
    task_tcb_t *t = *head;
    *head = t->next;
    t->next = 0;
    return t;
}

void mutex_lock(mutex_t *m)
{
    uint32_t saved = critical_enter();

    if (!m->locked) {
        m->locked = 1;
        m->owner = current_task;
        critical_exit(saved);
        return;
    }

    /* Priority inheritance */
    if (current_task->priority > m->owner->priority) {
        if (m->owner->state == TASK_READY) {
            sched_block(m->owner);
            m->owner->priority = current_task->priority;
            sched_ready(m->owner);
        } else {
            m->owner->priority = current_task->priority;
        }
    }

    /* Block current task and yield through trap path */
    sched_block(current_task);
    waitq_insert(&m->wait_queue, current_task);
    critical_exit(saved);

    /* ecall triggers trap -> schedule picks next ready task */
    task_yield();
}

void mutex_unlock(mutex_t *m)
{
    uint32_t saved = critical_enter();

    if (m->owner != current_task) {
        critical_exit(saved);
        return;
    }

    /* Restore base priority */
    current_task->priority = current_task->base_priority;

    task_tcb_t *waiter = waitq_pop(&m->wait_queue);
    if (waiter) {
        m->owner = waiter;
        sched_ready(waiter);
    } else {
        m->locked = 0;
        m->owner = 0;
    }

    critical_exit(saved);

    /* Yield to let higher-priority woken task run */
    task_yield();
}
