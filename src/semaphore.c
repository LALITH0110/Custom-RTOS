#include "rtos.h"

void sem_init(semaphore_t *s, int initial)
{
    s->count = initial;
    s->wait_queue = 0;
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

void sem_wait(semaphore_t *s)
{
    uint32_t saved = critical_enter();

    if (s->count > 0) {
        s->count--;
        critical_exit(saved);
        return;
    }

    sched_block(current_task);
    waitq_insert(&s->wait_queue, current_task);
    critical_exit(saved);

    task_yield();
}

void sem_post(semaphore_t *s)
{
    uint32_t saved = critical_enter();

    task_tcb_t *waiter = waitq_pop(&s->wait_queue);
    if (waiter) {
        sched_ready(waiter);
        critical_exit(saved);
        task_yield();
    } else {
        s->count++;
        critical_exit(saved);
    }
}
