#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

/* ── I/O port helpers ───────────────────────────────────────────────────── */

static inline void outb(uint16_t port, uint8_t val)
{
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void io_wait(void)
{
    outb(0x80, 0);
}

/* ── String / memory functions ──────────────────────────────────────────── */

size_t   strlen(const char *str);
int      strcmp(const char *s1, const char *s2);
int      strncmp(const char *s1, const char *s2, size_t n);
char    *strcpy(char *dest, const char *src);
char    *strncpy(char *dest, const char *src, size_t n);
char    *strcat(char *dest, const char *src);
void    *memset(void *ptr, int value, size_t num);
void    *memcpy(void *dest, const void *src, size_t num);
int      memcmp(const void *s1, const void *s2, size_t n);

/* ── Number formatting ──────────────────────────────────────────────────── */

char *itoa(int value, char *str, int base);
char *utoa(uint32_t value, char *str, int base);

/* ── Kernel output ──────────────────────────────────────────────────────── */

void kprintf(const char *fmt, ...);
void kpanic(const char *msg) __attribute__((noreturn));

#endif /* KERNEL_H */
