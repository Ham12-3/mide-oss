#include "../include/kernel.h"
#include "../include/multiboot.h"
#include "../include/vga.h"
#include "../include/gdt.h"
#include "../include/idt.h"
#include "../include/isr.h"
#include "../include/pic.h"
#include "../include/timer.h"
#include "../include/keyboard.h"
#include "../include/pmm.h"
#include "../include/paging.h"
#include "../include/fs.h"
#include "../include/shell.h"

/* ── ASCII splash art ───────────────────────────────────────────────────── */

static const char *splash_lines[] = {
    "  _   _               ___  ____  ",
    " | \\ | | _____   __ / _ \\/ ___| ",
    " |  \\| |/ _ \\ \\ / // | | \\___ \\ ",
    " | |\\  | (_) \\ V / | |_| |___) |",
    " |_| \\_|\\___/ \\_/   \\___/|____/ ",
    NULL
};

static void print_splash(void)
{
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    for (int i = 0; splash_lines[i]; i++) {
        vga_puts(splash_lines[i]);
        vga_putchar('\n');
    }
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("\n       NovOS v1.0.0  |  Minimal Bare-Metal Operating System\n");
    vga_set_color(VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
    vga_puts("       i686 Protected Mode  |  Built with i686-elf-gcc\n\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

static void boot_status(const char *name, int ok)
{
    vga_puts("  [");
    if (ok) {
        vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        vga_puts(" OK ");
    } else {
        vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_puts("FAIL");
    }
    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("] ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts(name);
    vga_putchar('\n');
}

/* ── Kernel entry ───────────────────────────────────────────────────────── */

/*
 * Called by the bootloader with:
 *   magic  — should equal MULTIBOOT_MAGIC (0x2BADB002)
 *   mbi    — pointer to multiboot info structure
 */
void kernel_main(uint32_t magic, multiboot_info_t *mbi)
{
    /* VGA must be first so we can display anything at all */
    vga_init();
    print_splash();

    vga_set_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_puts("Initializing NovOS...\n\n");

    /* Protected-mode infrastructure */
    gdt_init();
    boot_status("Global Descriptor Table (GDT)", 1);

    idt_init();
    boot_status("Interrupt Descriptor Table (IDT)", 1);

    pic_init();
    boot_status("Programmable Interrupt Controller (PIC) — remapped to 0x20/0x28", 1);

    timer_init(1000);   /* 1 000 Hz tick */
    boot_status("Programmable Interval Timer (PIT) @ 1000 Hz", 1);

    keyboard_init();
    boot_status("PS/2 Keyboard Driver", 1);

    /* Physical memory manager — requires multiboot memory map */
    int pmm_ok = (magic == MULTIBOOT_MAGIC) && (mbi->flags & (1 << 6));
    if (pmm_ok)
        pmm_init(mbi);
    else
        pmm_init(NULL);     /* fallback: assume 32 MiB */
    boot_status("Physical Memory Manager (bitmap allocator)", pmm_ok);

    paging_init();
    boot_status("Paging — identity mapped (first 8 MiB)", 1);

    fs_init();
    boot_status("In-Memory Filesystem (RAMFS)", 1);

    /* Enable hardware interrupts */
    __asm__ volatile ("sti");

    /* Welcome banner */
    vga_putchar('\n');
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts(" System ready.  Type 'help' for a list of commands.\n\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    shell_init();
    shell_run();   /* never returns */

    /* Should never reach here */
    __asm__ volatile ("cli");
    for (;;) __asm__ volatile ("hlt");
}
