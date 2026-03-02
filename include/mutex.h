#ifndef MUTEX_H
#define MUTEX_H

#include <stdint.h>
#include "task.h"

typedef struct {
    volatile int    locked;
    task_tcb_t     *owner;
    task_tcb_t     *wait_queue;   /* Priority-ordered wait queue */
} mutex_t;

void mutex_init(mutex_t *m);
void mutex_lock(mutex_t *m);
void mutex_unlock(mutex_t *m);

#endif /* MUTEX_H */
