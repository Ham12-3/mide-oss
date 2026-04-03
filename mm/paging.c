#include "../include/paging.h"
#include "../include/kernel.h"

/*
 * Minimal paging setup — identity maps the first 8 MiB (two page tables).
 *
 * Physical address == virtual address for the entire kernel address space.
 * This lets us enable CR0.PG without moving anything.
 *
 * Layout:
 *   page_directory[0] → page_table_0  (covers 0x000000 – 0x3FFFFF)
 *   page_directory[1] → page_table_1  (covers 0x400000 – 0x7FFFFF)
 *   page_directory[2..1023] → not present
 */

#define ENTRIES 1024

static uint32_t page_directory[ENTRIES] __attribute__((aligned(4096)));
static uint32_t page_table_0[ENTRIES]   __attribute__((aligned(4096)));
static uint32_t page_table_1[ENTRIES]   __attribute__((aligned(4096)));

static void load_cr3(uint32_t addr)
{
    __asm__ volatile ("mov %0, %%cr3" : : "r"(addr) : "memory");
}

static void enable_cr0_pg(void)
{
    uint32_t cr0;
    __asm__ volatile ("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u;
    __asm__ volatile ("mov %0, %%cr0" : : "r"(cr0) : "memory");
}

void paging_init(void)
{
    /* Identity-map 0 – 4 MiB */
    for (int i = 0; i < ENTRIES; i++)
        page_table_0[i] = (uint32_t)(i * 0x1000) | PAGE_PRESENT | PAGE_WRITABLE;

    /* Identity-map 4 – 8 MiB */
    for (int i = 0; i < ENTRIES; i++)
        page_table_1[i] = (uint32_t)(0x400000 + i * 0x1000) | PAGE_PRESENT | PAGE_WRITABLE;

    /* Clear page directory (mark all entries not-present) */
    for (int i = 0; i < ENTRIES; i++)
        page_directory[i] = PAGE_WRITABLE;   /* present bit clear */

    page_directory[0] = (uint32_t)page_table_0 | PAGE_PRESENT | PAGE_WRITABLE;
    page_directory[1] = (uint32_t)page_table_1 | PAGE_PRESENT | PAGE_WRITABLE;

    load_cr3((uint32_t)page_directory);
    enable_cr0_pg();
}
