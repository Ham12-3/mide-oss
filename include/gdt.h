#ifndef GDT_H
#define GDT_H

#include <stdint.h>

/* One GDT entry (8 bytes) */
typedef struct {
    uint16_t limit_low;     /* lower 16 bits of limit */
    uint16_t base_low;      /* lower 16 bits of base  */
    uint8_t  base_middle;   /* next  8 bits of base   */
    uint8_t  access;        /* access flags            */
    uint8_t  granularity;   /* upper 4 bits of limit + flags */
    uint8_t  base_high;     /* highest 8 bits of base */
} __attribute__((packed)) gdt_entry_t;

/* GDT pointer loaded via lgdt */
typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) gdt_ptr_t;

void gdt_init(void);

/* Defined in gdt.asm — loads the GDT and reloads segment registers */
extern void gdt_flush(uint32_t gdt_ptr_addr);

#endif /* GDT_H */
