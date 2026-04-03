#include "../include/keyboard.h"
#include "../include/isr.h"
#include "../include/pic.h"
#include "../include/kernel.h"

#define KBD_DATA_PORT   0x60
#define BUF_SIZE        256

/* ── Circular key buffer ────────────────────────────────────────────────── */

static volatile char  key_buf[BUF_SIZE];
static volatile int   buf_head = 0;
static volatile int   buf_tail = 0;

static void buf_push(char c)
{
    int next = (buf_head + 1) % BUF_SIZE;
    if (next != buf_tail) {     /* drop if buffer is full */
        key_buf[buf_head] = c;
        buf_head = next;
    }
}

/* ── Scancode set 1 → ASCII tables ─────────────────────────────────────── */

static const char sc_normal[] = {
    0, 27,
    '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,                          /* Left Ctrl */
    'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,                          /* Left Shift */
    '\\','z','x','c','v','b','n','m',',','.','/',
    0,                          /* Right Shift */
    '*',
    0,                          /* Left Alt */
    ' ',
};

static const char sc_shift[] = {
    0, 27,
    '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,
    'A','S','D','F','G','H','J','K','L',':','"','~',
    0,
    '|','Z','X','C','V','B','N','M','<','>','?',
    0,
    '*', 0, ' ',
};

/* ── Modifier state ─────────────────────────────────────────────────────── */

static int shift   = 0;
static int caps    = 0;
static int extend  = 0;         /* set after 0xE0 prefix byte */

/* ── IRQ1 handler ───────────────────────────────────────────────────────── */

static void kbd_irq(registers_t *regs)
{
    (void)regs;
    uint8_t sc = inb(KBD_DATA_PORT);

    /* Extended key prefix */
    if (sc == 0xE0) { extend = 1; return; }

    /* Key release */
    if (sc & 0x80) {
        sc &= 0x7F;
        if (!extend && (sc == 0x2A || sc == 0x36)) shift = 0;
        extend = 0;
        return;
    }

    /* Extended keys — arrow cluster */
    if (extend) {
        extend = 0;
        switch (sc) {
            case 0x48: buf_push(KEY_SPECIAL_UP);    return;
            case 0x50: buf_push(KEY_SPECIAL_DOWN);  return;
            case 0x4B: buf_push(KEY_SPECIAL_LEFT);  return;
            case 0x4D: buf_push(KEY_SPECIAL_RIGHT); return;
        }
        return;
    }

    /* Modifier keys */
    if (sc == 0x2A || sc == 0x36) { shift = 1; return; }
    if (sc == 0x3A) { caps = !caps; return; }

    /* Regular key */
    if (sc < (uint8_t)sizeof(sc_normal)) {
        char c = shift ? sc_shift[sc] : sc_normal[sc];
        if (!c) return;

        /* Apply Caps Lock to alphabetic keys */
        if (caps) {
            if (c >= 'a' && c <= 'z') c -= 32;
            else if (c >= 'A' && c <= 'Z') c += 32;
        }
        buf_push(c);
    }
}

/* ── Public API ─────────────────────────────────────────────────────────── */

void keyboard_init(void)
{
    isr_register_handler(33, kbd_irq);  /* IRQ1 → vector 33 */
    pic_clear_mask(1);
}

char keyboard_getchar(void)
{
    /* Spin (halt) until a key arrives */
    while (buf_head == buf_tail)
        __asm__ volatile ("hlt");

    char c = key_buf[buf_tail];
    buf_tail = (buf_tail + 1) % BUF_SIZE;
    return c;
}

int keyboard_has_input(void)
{
    return buf_head != buf_tail;
}
