#ifndef SEMAPHORE_H
#define SEMAPHORE_H

#include <stdint.h>
#include "task.h"

typedef struct {
    volatile int    count;
    task_tcb_t     *wait_queue;   /* Priority-ordered */
} semaphore_t;

void sem_init(semaphore_t *s, int initial);
void sem_wait(semaphore_t *s);
void sem_post(semaphore_t *s);

#endif /* SEMAPHORE_H */
