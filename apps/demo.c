#include "rtos.h"

/* ========== Demo 1: Round-Robin ========== */

static volatile int rr_done = 0;

static void rr_task(void *arg)
{
    int id = (int)(uint32_t)arg;
    for (int i = 0; i < 3; i++) {
        uart_puts("[RR-");
        uart_put_dec(id);
        uart_puts("] step ");
        uart_put_dec(i);
        uart_putc('\n');
        task_yield();
    }
    uart_puts("[RR-");
    uart_put_dec(id);
    uart_puts("] done\n");
    rr_done++;
}

/* ========== Demo 2: Producer/Consumer ========== */

static queue_t msg_queue;
static volatile int producer_done = 0;

static void producer_task(void *arg)
{
    int id = (int)(uint32_t)arg;
    char msg[8];
    for (int i = 0; i < 4; i++) {
        msg[0] = 'P';
        msg[1] = '0' + id;
        msg[2] = ':';
        msg[3] = '0' + i;
        msg[4] = '\0';
        uart_puts("[prod-");
        uart_put_dec(id);
        uart_puts("] send ");
        uart_puts(msg);
        uart_putc('\n');
        queue_send(&msg_queue, msg, 5);
    }
    producer_done++;
}

static void consumer_task(void *arg)
{
    (void)arg;
    char msg[8];
    for (int i = 0; i < 8; i++) {
        queue_recv(&msg_queue, msg, 8);
        uart_puts("[consumer] got ");
        uart_puts(msg);
        uart_putc('\n');
    }
    uart_puts("[consumer] done\n");
}

/* ========== Demo 3: Priority Inversion ========== */

static mutex_t shared_mutex;
static volatile int mutex_grabbed = 0;

static void low_task(void *arg)
{
    (void)arg;
    uart_puts("[L] acquiring mutex\n");
    mutex_lock(&shared_mutex);
    uart_puts("[L] got mutex, working...\n");
    mutex_grabbed = 1;
    for (volatile int i = 0; i < 500000; i++);
    uart_puts("[L] releasing mutex\n");
    mutex_unlock(&shared_mutex);
    uart_puts("[L] done\n");
}

static void med_task(void *arg)
{
    (void)arg;
    uart_puts("[M] running (would starve L without inheritance)\n");
    for (volatile int i = 0; i < 300000; i++);
    uart_puts("[M] done\n");
}

static void high_task(void *arg)
{
    (void)arg;
    while (!mutex_grabbed)
        task_yield();
    uart_puts("[H] trying mutex (L should get boosted past M)\n");
    mutex_lock(&shared_mutex);
    uart_puts("[H] got mutex -- priority inheritance worked!\n");
    mutex_unlock(&shared_mutex);
    uart_puts("[H] done\n");
}

/* ========== Master controller (priority 1 -- lowest non-idle) ========== */

static void controller(void *arg)
{
    (void)arg;

    /* Demo 1: create equal-priority tasks, then wait for them */
    uart_puts("\n=== Demo 1: Round-Robin ===\n");
    rr_done = 0;
    task_create("rr-1", rr_task, (void *)1, 4);
    task_create("rr-2", rr_task, (void *)2, 4);
    task_create("rr-3", rr_task, (void *)3, 4);
    while (rr_done < 3)
        task_yield();

    /* Demo 2 */
    uart_puts("\n=== Demo 2: Producer/Consumer Queue ===\n");
    queue_init(&msg_queue, 4);
    producer_done = 0;
    /* producers at same prio as consumer so they interleave */
    task_create("prod-1",   producer_task, (void *)1, 3);
    task_create("prod-2",   producer_task, (void *)2, 3);
    task_create("consumer", consumer_task, (void *)0, 3);
    while (producer_done < 2)
        task_yield();
    uart_puts("[ctrl] queue demo done\n");

    /* Demo 3: priority inversion */
    uart_puts("\n=== Demo 3: Priority Inversion ===\n");
    mutex_init(&shared_mutex);
    mutex_grabbed = 0;

    /*
     * Create low first, temporarily raise controller to prio 2 so we
     * remain runnable. Then yield so low (prio 2) runs and grabs mutex.
     * Then create med (prio 4) and high (prio 5).
     */
    task_create("low", low_task, (void *)0, 2);
    /* Yield until low grabs the mutex */
    while (!mutex_grabbed)
        task_yield();

    /* Now create med + high. Low still holds mutex. */
    task_create("med",  med_task,  (void *)0, 4);
    task_create("high", high_task, (void *)0, 5);

    for (int i = 0; i < 40; i++)
        task_yield();

    uart_puts("\n=== All demos complete ===\n");
    while (1)
        task_yield();
}

void demo_main(void)
{
    /* Controller at priority 1 -- all demo tasks run at higher priorities */
    task_create("ctrl", controller, (void *)0, 1);
    sched_start();
}
