#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void     timer_init(uint32_t frequency); /* call before enabling interrupts */
uint32_t timer_get_ticks(void);
void     timer_wait(uint32_t ms);

#endif /* TIMER_H */
