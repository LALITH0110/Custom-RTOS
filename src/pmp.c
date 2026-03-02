#include "rtos.h"

/*
 * PMP configuration for QEMU virt machine.
 *
 * Entry 0: Kernel code   (0x80000000 - kernel_end) RX
 * Entry 1: Kernel data   (kernel_end - heap_end)   RW
 * Entry 2: UART MMIO     (0x10000000 region)       RW
 * Entry 3: CLINT MMIO    (0x02000000 region)       RW
 * Entry 4-5: Per-task stack                         RW
 *
 * Using TOR (Top of Range) mode for most entries.
 * Using NAPOT for MMIO regions.
 */

extern char _bss_end[];
extern char _kernel_end[];

/* NAPOT address encoding: addr = (base | ((size/2)-1)) >> 2 */
static uint32_t napot_addr(uint32_t base, uint32_t size)
{
    return (base | ((size >> 1) - 1)) >> 2;
}

void pmp_init(void)
{
    /*
     * Initial PMP: allow M-mode full access everywhere.
     * Entry 0: NAPOT covering all of memory, RWX + locked=0
     * This is the boot config; pmp_configure_task overrides per-task.
     */
    uint32_t addr = napot_addr(0x00000000, 0x80000000); /* 2GB */
    __asm__ volatile ("csrw pmpaddr0, %0" :: "r"(addr));

    /* NAPOT, RWX */
    uint32_t cfg = PMP_NAPOT | PMP_R | PMP_W | PMP_X;
    __asm__ volatile ("csrw pmpcfg0, %0" :: "r"(cfg));
}

void pmp_configure_task(task_tcb_t *task)
{
    if (!task)
        return;

    /*
     * PMP entries (TOR mode requires sequential base/top pairs):
     *
     * pmpaddr0 = 0 (base for entry 1)
     * Entry 0: OFF (base address 0)
     *
     * pmpaddr1 = kernel_end >> 2
     * Entry 1: TOR, 0 .. kernel_end, RWX (kernel region)
     *
     * pmpaddr2 = napot for UART (0x10000000, 4KB)
     * Entry 2: NAPOT, RW (UART)
     *
     * pmpaddr3 = napot for CLINT (0x02000000, 64KB)
     * Entry 3: NAPOT, RW (CLINT)
     *
     * pmpaddr4 = task stack base >> 2
     * pmpaddr5 = task stack top >> 2
     * Entry 4: OFF (base for TOR pair)
     * Entry 5: TOR, RW (task stack)
     *
     * pmpaddr6 = napot for all DRAM (0x80000000, 128MB)
     * Entry 6: NAPOT, R (read-only access to rest of DRAM for .rodata etc)
     */

    uint32_t stack_base = (uint32_t)&task->stack[0];
    uint32_t stack_top  = (uint32_t)&task->stack[TASK_STACK_SIZE / 4];

    /* Write addresses */
    uint32_t a0 = 0;
    uint32_t a1 = (uint32_t)_kernel_end >> 2;
    uint32_t a2 = napot_addr(UART0_BASE, 0x1000);        /* 4KB UART */
    uint32_t a3 = napot_addr(CLINT_BASE, 0x10000);       /* 64KB CLINT */
    uint32_t a4 = stack_base >> 2;
    uint32_t a5 = stack_top >> 2;
    uint32_t a6 = napot_addr(DRAM_BASE, 0x08000000);     /* 128MB DRAM read */

    __asm__ volatile ("csrw pmpaddr0, %0" :: "r"(a0));
    __asm__ volatile ("csrw pmpaddr1, %0" :: "r"(a1));
    __asm__ volatile ("csrw pmpaddr2, %0" :: "r"(a2));
    __asm__ volatile ("csrw pmpaddr3, %0" :: "r"(a3));
    __asm__ volatile ("csrw pmpaddr4, %0" :: "r"(a4));
    __asm__ volatile ("csrw pmpaddr5, %0" :: "r"(a5));
    __asm__ volatile ("csrw pmpaddr6, %0" :: "r"(a6));

    /*
     * pmpcfg0 holds configs for entries 0-3 (one byte each)
     * pmpcfg1 holds configs for entries 4-7
     */
    uint32_t cfg0 =
        (PMP_OFF)                               << 0  |  /* Entry 0: OFF (base) */
        (PMP_TOR | PMP_R | PMP_W | PMP_X)       << 8  |  /* Entry 1: kernel RWX */
        (PMP_NAPOT | PMP_R | PMP_W)              << 16 |  /* Entry 2: UART RW */
        (PMP_NAPOT | PMP_R | PMP_W)              << 24;   /* Entry 3: CLINT RW */

    uint32_t cfg1 =
        (PMP_OFF)                               << 0  |  /* Entry 4: OFF (base for TOR) */
        (PMP_TOR | PMP_R | PMP_W)               << 8  |  /* Entry 5: task stack RW */
        (PMP_NAPOT | PMP_R)                      << 16 |  /* Entry 6: DRAM read-only */
        0;                                                /* Entry 7: unused */

    __asm__ volatile ("csrw pmpcfg0, %0" :: "r"(cfg0));
    __asm__ volatile ("csrw pmpcfg1, %0" :: "r"(cfg1));
}
