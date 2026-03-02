#include "platform.h"
#include <stdint.h>

#define MTIMECMP_LO (*(volatile uint32_t *)(CLINT_MTIMECMP))
#define MTIMECMP_HI (*(volatile uint32_t *)(CLINT_MTIMECMP + 4))
#define MTIME_LO    (*(volatile uint32_t *)(CLINT_MTIME))
#define MTIME_HI    (*(volatile uint32_t *)(CLINT_MTIME + 4))

static uint64_t read_mtime(void)
{
    uint32_t hi, lo, hi2;
    do {
        hi  = MTIME_HI;
        lo  = MTIME_LO;
        hi2 = MTIME_HI;
    } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}

static void write_mtimecmp(uint64_t val)
{
    /* Write hi first as max to prevent spurious interrupt */
    MTIMECMP_HI = 0xFFFFFFFF;
    MTIMECMP_LO = (uint32_t)(val & 0xFFFFFFFF);
    MTIMECMP_HI = (uint32_t)(val >> 32);
}

void timer_init(void)
{
    uint64_t now = read_mtime();
    write_mtimecmp(now + TICK_INTERVAL);
}

void timer_reload(void)
{
    uint64_t now = read_mtime();
    write_mtimecmp(now + TICK_INTERVAL);
}
