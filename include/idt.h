#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* One IDT gate descriptor (8 bytes) */
typedef struct {
    uint16_t base_lo;   /* lower 16 bits of handler address */
    uint16_t sel;       /* kernel segment selector           */
    uint8_t  always0;
    uint8_t  flags;     /* gate type, DPL, present bit       */
    uint16_t base_hi;   /* upper 16 bits of handler address  */
} __attribute__((packed)) idt_entry_t;

/* IDT pointer loaded via lidt */
typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) idt_ptr_t;

void idt_init(void);
void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags);

#endif /* IDT_H */
