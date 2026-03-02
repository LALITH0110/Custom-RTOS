#ifndef QUEUE_H
#define QUEUE_H

#include <stdint.h>
#include "mutex.h"
#include "semaphore.h"

#define QUEUE_MAX_SIZE  16
#define QUEUE_MSG_SIZE  32

typedef struct {
    uint8_t      buf[QUEUE_MAX_SIZE][QUEUE_MSG_SIZE];
    int          head;
    int          tail;
    int          capacity;
    mutex_t      lock;
    semaphore_t  items;    /* Count of items in queue */
    semaphore_t  spaces;   /* Count of free slots */
} queue_t;

void queue_init(queue_t *q, int capacity);
void queue_send(queue_t *q, const void *msg, int size);
void queue_recv(queue_t *q, void *msg, int size);

#endif /* QUEUE_H */
