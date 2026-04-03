#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

/* Special key return values from keyboard_getchar() — in non-printable range */
#define KEY_SPECIAL_UP    0x01
#define KEY_SPECIAL_DOWN  0x02
#define KEY_SPECIAL_LEFT  0x03
#define KEY_SPECIAL_RIGHT 0x04

void keyboard_init(void);
char keyboard_getchar(void);   /* blocks until a key is available */
int  keyboard_has_input(void); /* non-blocking check */

#endif /* KEYBOARD_H */
