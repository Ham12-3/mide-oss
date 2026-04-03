#include "../include/timer.h"
#include "../include/isr.h"
#include "../include/pic.h"
#include "../include/kernel.h"

#define PIT_CHANNEL0   0x40
#define PIT_COMMAND    0x43
#define PIT_BASE_HZ    1193182u   /* PIT oscillator frequency in Hz */

static volatile uint32_t ticks = 0;
static uint32_t          tick_hz = 1000;

static void timer_irq(registers_t *regs)
{
    (void)regs;
    ticks++;
}

void timer_init(uint32_t frequency)
{
    tick_hz = frequency;
    uint32_t divisor = PIT_BASE_HZ / frequency;

    outb(PIT_COMMAND, 0x36);              /* channel 0, lo/hi, square wave */
    outb(PIT_CHANNEL0, divisor & 0xFF);
    outb(PIT_CHANNEL0, (divisor >> 8) & 0xFF);

    isr_register_handler(32, timer_irq); /* IRQ0 → vector 32 */
    pic_clear_mask(0);
}

uint32_t timer_get_ticks(void)
{
    return ticks;
}

void timer_wait(uint32_t ms)
{
    uint32_t end = ticks + (ms * tick_hz / 1000);
    while (ticks < end)
        __asm__ volatile ("hlt");
}
