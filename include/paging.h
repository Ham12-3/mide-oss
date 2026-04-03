#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>

/* Page entry flag bits */
#define PAGE_PRESENT   0x001
#define PAGE_WRITABLE  0x002
#define PAGE_USER      0x004

/* Sets up identity-mapped paging for the first 4 MiB and enables CR0.PG */
void paging_init(void);

#endif /* PAGING_H */
