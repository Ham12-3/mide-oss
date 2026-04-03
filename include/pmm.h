#ifndef PMM_H
#define PMM_H

#include <stdint.h>
#include <stddef.h>
#include "multiboot.h"

#define PAGE_SIZE 4096

void     pmm_init(multiboot_info_t *mbi);
void    *pmm_alloc(void);           /* allocates one 4 KiB page  */
void     pmm_free(void *addr);

uint32_t pmm_get_total(void);       /* bytes of total RAM        */
uint32_t pmm_get_used(void);        /* bytes currently allocated */
uint32_t pmm_get_free(void);        /* bytes currently free      */

#endif /* PMM_H */
