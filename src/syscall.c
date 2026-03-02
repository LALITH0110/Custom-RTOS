#include "rtos.h"

/*
 * Syscall handler: dispatches ecall from U-mode.
 * Syscall number in a7, args in a0-a2.
 * frame->mepc must be advanced past ecall (4 bytes).
 */
void syscall_handler(trap_frame_t *frame)
{
    uint32_t syscall_num = frame->a7;
    uint32_t arg0 = frame->a0;
    uint32_t arg1 = frame->a1;
    uint32_t arg2 = frame->a2;

    /* Advance past ecall instruction */
    frame->mepc += 4;

    switch (syscall_num) {
    case SYS_YIELD:
        schedule();
        break;

    case SYS_MUTEX_LOCK:
        mutex_lock((mutex_t *)arg0);
        break;

    case SYS_MUTEX_UNLOCK:
        mutex_unlock((mutex_t *)arg0);
        break;

    case SYS_SEM_WAIT:
        sem_wait((semaphore_t *)arg0);
        break;

    case SYS_SEM_POST:
        sem_post((semaphore_t *)arg0);
        break;

    case SYS_QUEUE_SEND:
        queue_send((queue_t *)arg0, (const void *)arg1, (int)arg2);
        break;

    case SYS_QUEUE_RECV:
        queue_recv((queue_t *)arg0, (void *)arg1, (int)arg2);
        break;

    case SYS_EXIT:
        task_exit();
        break;

    default:
        uart_puts("[kernel] Unknown syscall: ");
        uart_put_dec(syscall_num);
        uart_putc('\n');
        break;
    }
}
