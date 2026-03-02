#include "platform.h"
#include "csr.h"
#include "rtos.h"

extern void trap_entry(void);
extern void demo_main(void);

volatile uint32_t tick_count = 0;

/*
 * C trap handler -- called from trap.S with frame pointer.
 * trap.S has already saved all registers. After return, trap.S
 * restores from current_task->sp (which schedule() may have changed).
 */
void trap_handler(trap_frame_t *frame)
{
    uint32_t mcause = csr_read(mcause);

    if (MCAUSE_IS_INTERRUPT(mcause)) {
        uint32_t code = MCAUSE_CODE(mcause);
        switch (code) {
        case IRQ_M_TIMER:
            tick_count++;
            timer_reload();
            if (tick_count % 100 == 0) {
                uart_puts("[tick] ");
                uart_put_dec(tick_count / 100);
                uart_puts("s\n");
            }
            /* Preemptive reschedule */
            schedule();
            break;
        default:
            uart_puts("[trap] Unknown IRQ: ");
            uart_put_dec(code);
            uart_putc('\n');
            break;
        }
    } else {
        uint32_t code = MCAUSE_CODE(mcause);
        switch (code) {
        case MCAUSE_ECALL_M:
            frame->mepc += 4;
            schedule();
            break;

        case MCAUSE_ECALL_U:
            frame->mepc += 4;
            syscall_handler(frame);
            break;

        case MCAUSE_INSTR_FAULT:
        case MCAUSE_LOAD_FAULT:
        case MCAUSE_STORE_FAULT:
            uart_puts("[FAULT] Task '");
            if (current_task)
                uart_puts(current_task->name);
            uart_puts("' access violation at pc=");
            uart_put_hex(frame->mepc);
            uart_puts(" mcause=");
            uart_put_dec(code);
            uart_putc('\n');
            if (current_task) {
                current_task->state = TASK_DEAD;
                schedule();
            }
            break;

        default:
            uart_puts("[trap] Exception: mcause=");
            uart_put_hex(mcause);
            uart_puts(" mepc=");
            uart_put_hex(frame->mepc);
            uart_putc('\n');
            if (current_task) {
                current_task->state = TASK_DEAD;
                schedule();
            }
            break;
        }
    }
}

void main(void)
{
    uart_init();
    uart_puts("\n=== Custom RTOS for RISC-V ===\n");

    csr_write(mtvec, (uint32_t)trap_entry);

    timer_init();
    task_init();
    scheduler_init();
    pmp_init();

    csr_set(mie, MIE_MTIE);
    csr_set(mstatus, MSTATUS_MIE);

    uart_puts("[kernel] Subsystems initialized\n");

    demo_main();

    uart_puts("[kernel] PANIC: returned to main\n");
    while (1)
        __asm__ volatile ("wfi");
}
