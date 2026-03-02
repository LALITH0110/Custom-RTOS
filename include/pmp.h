#ifndef PMP_H
#define PMP_H

#include <stdint.h>
#include "task.h"

/* PMP permission bits */
#define PMP_R  (1 << 0)
#define PMP_W  (1 << 1)
#define PMP_X  (1 << 2)

/* PMP address matching modes */
#define PMP_OFF   0
#define PMP_TOR   (1 << 3)  /* Top of Range */
#define PMP_NA4   (2 << 3)  /* Naturally aligned 4-byte */
#define PMP_NAPOT (3 << 3)  /* Naturally aligned power-of-two */

/* PMP lock bit */
#define PMP_L  (1 << 7)

void pmp_init(void);
void pmp_configure_task(task_tcb_t *task);

#endif /* PMP_H */
