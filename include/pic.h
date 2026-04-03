#ifndef PIC_H
#define PIC_H

#include <stdint.h>

/* I/O ports */
#define PIC1_COMMAND  0x20
#define PIC1_DATA     0x21
#define PIC2_COMMAND  0xA0
#define PIC2_DATA     0xA1

/* End-of-interrupt command code */
#define PIC_EOI  0x20

void pic_init(void);
void pic_send_eoi(uint8_t irq);   /* irq is 0-15, not the remapped vector */
void pic_set_mask(uint8_t irq);
void pic_clear_mask(uint8_t irq);

#endif /* PIC_H */
