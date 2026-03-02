#include "rtos.h"
#include <string.h>

void queue_init(queue_t *q, int capacity)
{
    if (capacity > QUEUE_MAX_SIZE)
        capacity = QUEUE_MAX_SIZE;
    q->head = 0;
    q->tail = 0;
    q->capacity = capacity;
    mutex_init(&q->lock);
    sem_init(&q->items, 0);
    sem_init(&q->spaces, capacity);
}

void queue_send(queue_t *q, const void *msg, int size)
{
    if (size > QUEUE_MSG_SIZE)
        size = QUEUE_MSG_SIZE;

    sem_wait(&q->spaces);
    mutex_lock(&q->lock);

    memcpy(q->buf[q->tail], msg, size);
    q->tail = (q->tail + 1) % q->capacity;

    mutex_unlock(&q->lock);
    sem_post(&q->items);
}

void queue_recv(queue_t *q, void *msg, int size)
{
    if (size > QUEUE_MSG_SIZE)
        size = QUEUE_MSG_SIZE;

    sem_wait(&q->items);
    mutex_lock(&q->lock);

    memcpy(msg, q->buf[q->head], size);
    q->head = (q->head + 1) % q->capacity;

    mutex_unlock(&q->lock);
    sem_post(&q->spaces);
}
