/*
 * Freestanding C runtime helpers — string, memory, and formatted output.
 * No libc is available in the kernel; everything lives here.
 */

#include "../include/kernel.h"
#include "../include/vga.h"

/* ── String ─────────────────────────────────────────────────────────────── */

size_t strlen(const char *str)
{
    size_t n = 0;
    while (str[n]) n++;
    return n;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && (*s1 == *s2)) { s1++; s2++; }
    return (int)(unsigned char)*s1 - (int)(unsigned char)*s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    while (n && *s1 && (*s1 == *s2)) { s1++; s2++; n--; }
    if (!n) return 0;
    return (int)(unsigned char)*s1 - (int)(unsigned char)*s2;
}

char *strcpy(char *dest, const char *src)
{
    char *ret = dest;
    while ((*dest++ = *src++));
    return ret;
}

char *strncpy(char *dest, const char *src, size_t n)
{
    size_t i;
    for (i = 0; i < n && src[i]; i++) dest[i] = src[i];
    for (; i < n; i++) dest[i] = '\0';
    return dest;
}

char *strcat(char *dest, const char *src)
{
    char *ret = dest;
    while (*dest) dest++;
    while ((*dest++ = *src++));
    return ret;
}

/* ── Memory ─────────────────────────────────────────────────────────────── */

void *memset(void *ptr, int value, size_t num)
{
    unsigned char *p = (unsigned char *)ptr;
    while (num--) *p++ = (unsigned char)value;
    return ptr;
}

void *memcpy(void *dest, const void *src, size_t num)
{
    unsigned char       *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;
    while (num--) *d++ = *s++;
    return dest;
}

int memcmp(const void *s1, const void *s2, size_t n)
{
    const unsigned char *p1 = (const unsigned char *)s1;
    const unsigned char *p2 = (const unsigned char *)s2;
    while (n--) {
        if (*p1 != *p2) return *p1 - *p2;
        p1++; p2++;
    }
    return 0;
}

/* ── Integer → string conversion ───────────────────────────────────────── */

static const char hex_digits[] = "0123456789abcdef";

char *itoa(int value, char *str, int base)
{
    char *ptr = str, *ptr1 = str, tmp;
    int   neg = 0;

    if (value < 0 && base == 10) { neg = 1; value = -value; }
    if (value == 0) { *ptr++ = '0'; *ptr = '\0'; return str; }

    while (value) {
        *ptr++ = hex_digits[value % base];
        value /= base;
    }
    if (neg) *ptr++ = '-';
    *ptr-- = '\0';
    while (ptr1 < ptr) { tmp = *ptr1; *ptr1++ = *ptr; *ptr-- = tmp; }
    return str;
}

char *utoa(uint32_t value, char *str, int base)
{
    char *ptr = str, *ptr1 = str, tmp;

    if (value == 0) { *ptr++ = '0'; *ptr = '\0'; return str; }
    while (value) {
        *ptr++ = hex_digits[value % (uint32_t)base];
        value /= (uint32_t)base;
    }
    *ptr-- = '\0';
    while (ptr1 < ptr) { tmp = *ptr1; *ptr1++ = *ptr; *ptr-- = tmp; }
    return str;
}

/* ── kprintf ────────────────────────────────────────────────────────────── */

void kprintf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    char buf[32];

    while (*fmt) {
        if (*fmt != '%') { vga_putchar(*fmt++); continue; }
        fmt++;
        switch (*fmt) {
            case 'd': itoa(va_arg(args, int),      buf, 10); vga_puts(buf); break;
            case 'u': utoa(va_arg(args, uint32_t), buf, 10); vga_puts(buf); break;
            case 'x': {
                uint32_t v = va_arg(args, uint32_t);
                vga_puts("0x"); utoa(v, buf, 16); vga_puts(buf);
                break;
            }
            case 's': vga_puts(va_arg(args, const char *)); break;
            case 'c': vga_putchar((char)va_arg(args, int));  break;
            case '%': vga_putchar('%'); break;
            default:  vga_putchar('%'); vga_putchar(*fmt); break;
        }
        fmt++;
    }
    va_end(args);
}

void kpanic(const char *msg)
{
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
    kprintf("\n\n *** KERNEL PANIC: %s ***\n", msg);
    __asm__ volatile ("cli");
    for (;;) __asm__ volatile ("hlt");
}
