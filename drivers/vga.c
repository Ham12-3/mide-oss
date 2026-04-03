#include "../include/vga.h"
#include "../include/kernel.h"

/* ── Hardware constants ─────────────────────────────────────────────────── */

#define VGA_MEMORY      ((uint16_t *)0xB8000)
#define VGA_CTRL_PORT   0x3D4
#define VGA_DATA_PORT   0x3D5

/* ── Module state ───────────────────────────────────────────────────────── */

static uint16_t *const vga_buf = VGA_MEMORY;
static int      vga_row   = 0;
static int      vga_col   = 0;
static uint8_t  vga_color = 0;   /* fg | (bg << 4) */

/* ── Helpers ────────────────────────────────────────────────────────────── */

static inline uint8_t make_color(vga_color_t fg, vga_color_t bg)
{
    return (uint8_t)fg | ((uint8_t)bg << 4);
}

static inline uint16_t make_entry(char c, uint8_t color)
{
    return (uint16_t)(unsigned char)c | ((uint16_t)color << 8);
}

static void scroll(void)
{
    /* Shift every row up by one */
    for (int y = 0; y < VGA_HEIGHT - 1; y++)
        for (int x = 0; x < VGA_WIDTH; x++)
            vga_buf[y * VGA_WIDTH + x] = vga_buf[(y + 1) * VGA_WIDTH + x];

    /* Blank the last row */
    for (int x = 0; x < VGA_WIDTH; x++)
        vga_buf[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = make_entry(' ', vga_color);

    vga_row = VGA_HEIGHT - 1;
}

/* ── Public API ─────────────────────────────────────────────────────────── */

void vga_init(void)
{
    vga_color = make_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_clear();
    vga_enable_cursor(14, 15);
}

void vga_clear(void)
{
    for (int y = 0; y < VGA_HEIGHT; y++)
        for (int x = 0; x < VGA_WIDTH; x++)
            vga_buf[y * VGA_WIDTH + x] = make_entry(' ', vga_color);
    vga_row = 0;
    vga_col = 0;
    vga_update_cursor();
}

void vga_putchar(char c)
{
    switch (c) {
        case '\n':
            vga_col = 0;
            vga_row++;
            break;
        case '\r':
            vga_col = 0;
            break;
        case '\t':
            vga_col = (vga_col + 8) & ~7;
            if (vga_col >= VGA_WIDTH) { vga_col = 0; vga_row++; }
            break;
        case '\b':
            if (vga_col > 0) {
                vga_col--;
                vga_buf[vga_row * VGA_WIDTH + vga_col] = make_entry(' ', vga_color);
            }
            break;
        default:
            vga_buf[vga_row * VGA_WIDTH + vga_col] = make_entry(c, vga_color);
            if (++vga_col >= VGA_WIDTH) { vga_col = 0; vga_row++; }
            break;
    }

    if (vga_row >= VGA_HEIGHT)
        scroll();

    vga_update_cursor();
}

void vga_puts(const char *str)
{
    while (*str) vga_putchar(*str++);
}

void vga_set_color(vga_color_t fg, vga_color_t bg)
{
    vga_color = make_color(fg, bg);
}

void vga_set_cursor(int x, int y)
{
    vga_col = x;
    vga_row = y;
    vga_update_cursor();
}

/* Enable blinking hardware cursor between scan lines [start, end] */
void vga_enable_cursor(uint8_t start, uint8_t end)
{
    outb(VGA_CTRL_PORT, 0x0A);
    outb(VGA_DATA_PORT, (inb(VGA_DATA_PORT) & 0xC0) | start);
    outb(VGA_CTRL_PORT, 0x0B);
    outb(VGA_DATA_PORT, (inb(VGA_DATA_PORT) & 0xE0) | end);
}

void vga_disable_cursor(void)
{
    outb(VGA_CTRL_PORT, 0x0A);
    outb(VGA_DATA_PORT, 0x20);
}

void vga_update_cursor(void)
{
    uint16_t pos = (uint16_t)(vga_row * VGA_WIDTH + vga_col);
    outb(VGA_CTRL_PORT, 0x0F); outb(VGA_DATA_PORT,  pos        & 0xFF);
    outb(VGA_CTRL_PORT, 0x0E); outb(VGA_DATA_PORT, (pos >> 8)  & 0xFF);
}

int vga_get_row(void) { return vga_row; }
int vga_get_col(void) { return vga_col; }
