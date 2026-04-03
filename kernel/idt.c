#include "../include/idt.h"
#include "../include/isr.h"
#include "../include/kernel.h"

#define IDT_ENTRIES 256

static idt_entry_t idt[IDT_ENTRIES];
static idt_ptr_t   idt_ptr;

void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags)
{
    idt[num].base_lo = base & 0xFFFF;
    idt[num].base_hi = (base >> 16) & 0xFFFF;
    idt[num].sel     = sel;
    idt[num].always0 = 0;
    idt[num].flags   = flags;
}

void idt_init(void)
{
    idt_ptr.limit = (uint16_t)(sizeof(idt_entry_t) * IDT_ENTRIES - 1);
    idt_ptr.base  = (uint32_t)&idt;

    memset(&idt, 0, sizeof(idt_entry_t) * IDT_ENTRIES);

    /* Kernel interrupt gates: present=1, DPL=0, 32-bit = 0x8E */
#define GATE(n, fn) idt_set_gate(n, (uint32_t)(fn), 0x08, 0x8E)

    /* Exceptions 0–31 */
    GATE( 0, isr0);  GATE( 1, isr1);  GATE( 2, isr2);  GATE( 3, isr3);
    GATE( 4, isr4);  GATE( 5, isr5);  GATE( 6, isr6);  GATE( 7, isr7);
    GATE( 8, isr8);  GATE( 9, isr9);  GATE(10, isr10); GATE(11, isr11);
    GATE(12, isr12); GATE(13, isr13); GATE(14, isr14); GATE(15, isr15);
    GATE(16, isr16); GATE(17, isr17); GATE(18, isr18); GATE(19, isr19);
    GATE(20, isr20); GATE(21, isr21); GATE(22, isr22); GATE(23, isr23);
    GATE(24, isr24); GATE(25, isr25); GATE(26, isr26); GATE(27, isr27);
    GATE(28, isr28); GATE(29, isr29); GATE(30, isr30); GATE(31, isr31);

    /* IRQs remapped to 32–47 */
    GATE(32, irq0);  GATE(33, irq1);  GATE(34, irq2);  GATE(35, irq3);
    GATE(36, irq4);  GATE(37, irq5);  GATE(38, irq6);  GATE(39, irq7);
    GATE(40, irq8);  GATE(41, irq9);  GATE(42, irq10); GATE(43, irq11);
    GATE(44, irq12); GATE(45, irq13); GATE(46, irq14); GATE(47, irq15);

#undef GATE

    __asm__ volatile ("lidt %0" : : "m"(idt_ptr));
}
