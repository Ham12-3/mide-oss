#include "../include/isr.h"
#include "../include/pic.h"
#include "../include/vga.h"
#include "../include/kernel.h"

static isr_t interrupt_handlers[256];

static const char *exception_names[] = {
    "Division Error",
    "Debug",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack-Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved",
    "x87 FP Exception",
    "Alignment Check",
    "Machine Check",
    "SIMD FP Exception",
    "Virtualization Exception",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Security Exception", "Reserved"
};

/* Called by isr_common_stub for exceptions (vectors 0–31) */
void isr_handler(registers_t *regs)
{
    if (interrupt_handlers[regs->int_no]) {
        interrupt_handlers[regs->int_no](regs);
        return;
    }

    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    kprintf("\n\n *** KERNEL EXCEPTION ***\n");
    kprintf(" %s  (vector %u, error 0x%x)\n",
            exception_names[regs->int_no], regs->int_no, regs->err_code);
    kprintf(" EIP=0x%x  CS=0x%x  EFLAGS=0x%x\n",
            regs->eip, regs->cs, regs->eflags);
    kprintf(" EAX=0x%x  EBX=0x%x  ECX=0x%x  EDX=0x%x\n",
            regs->eax, regs->ebx, regs->ecx, regs->edx);
    kprintf(" System halted.\n");

    __asm__ volatile ("cli");
    for (;;) __asm__ volatile ("hlt");
}

/* Called by irq_common_stub for hardware IRQs (vectors 32–47) */
void irq_handler(registers_t *regs)
{
    /* Send EOI — pic_send_eoi handles both master and slave */
    pic_send_eoi((uint8_t)(regs->int_no - 32));

    if (interrupt_handlers[regs->int_no]) {
        interrupt_handlers[regs->int_no](regs);
    }
}

void isr_register_handler(uint8_t n, isr_t handler)
{
    interrupt_handlers[n] = handler;
}
