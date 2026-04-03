#include "../include/fs.h"
#include "../include/kernel.h"

/* ── File data ──────────────────────────────────────────────────────────── */

static const char data_readme[] =
    "Welcome to NovOS!\n"
    "=================\n"
    "\n"
    "NovOS is a minimal bare-metal operating system written in C and x86\n"
    "assembly, built without any host libc or runtime support.\n"
    "\n"
    "Features\n"
    "--------\n"
    "  * Multiboot-compliant bootloader (NASM + GRUB)\n"
    "  * 32-bit protected mode with a proper GDT\n"
    "  * IDT with exception handlers for all 32 CPU exceptions\n"
    "  * PIC remapping (IRQs start at vector 32)\n"
    "  * VGA text-mode driver — 80x25, full colour, scrolling, blinking cursor\n"
    "  * PS/2 keyboard driver with interrupt-based input and arrow key support\n"
    "  * PIT driver at 1000 Hz for system uptime tracking\n"
    "  * Bitmap physical memory manager\n"
    "  * Identity-mapped paging (first 8 MiB)\n"
    "  * Interactive shell with command history\n"
    "  * In-memory read-only filesystem (this one!)\n"
    "\n"
    "Shell commands: help, clear, echo, reboot, meminfo, uptime, uname, ls, cat\n";

static const char data_motd[] =
    "Message of the Day\n"
    "==================\n"
    "\n"
    "  \"The best way to understand something is to build it from scratch.\"\n"
    "\n"
    "NovOS is an educational OS — read the source, break things, learn!\n";

static const char data_config[] =
    "[system]\n"
    "name    = NovOS\n"
    "version = 1.0.0\n"
    "arch    = i686\n"
    "\n"
    "[display]\n"
    "mode   = vga-text\n"
    "width  = 80\n"
    "height = 25\n"
    "\n"
    "[shell]\n"
    "prompt  = novos> \n"
    "history = 32\n"
    "timer   = 1000Hz\n";

static const char data_license[] =
    "MIT License\n"
    "\n"
    "Copyright (c) 2024 NovOS Contributors\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining a\n"
    "copy of this software and associated documentation files (the \"Software\"),\n"
    "to deal in the Software without restriction, including without limitation\n"
    "the rights to use, copy, modify, merge, publish, distribute, sublicense,\n"
    "and/or sell copies of the Software, and to permit persons to whom the\n"
    "Software is furnished to do so, subject to the following conditions:\n"
    "\n"
    "The above copyright notice and this permission notice shall be included in\n"
    "all copies or substantial portions of the Software.\n"
    "\n"
    "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS\n"
    "OR IMPLIED. IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES\n"
    "OR OTHER LIABILITY ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE.\n";

static const char data_hello[] =
    "Hello from NovOS!\n"
    "\n"
    "This is a simple text file stored in the in-memory filesystem.\n"
    "The filesystem is read-only and lives entirely in kernel BSS/rodata.\n";

/* ── File table ─────────────────────────────────────────────────────────── */

static fs_file_t files[] = {
    { "README.txt",  data_readme,  0 },
    { "motd.txt",    data_motd,    0 },
    { "config.ini",  data_config,  0 },
    { "LICENSE.txt", data_license, 0 },
    { "hello.txt",   data_hello,   0 },
};

#define NUM_FILES ((int)(sizeof(files) / sizeof(files[0])))

/* ── Public API ─────────────────────────────────────────────────────────── */

void fs_init(void)
{
    for (int i = 0; i < NUM_FILES; i++)
        files[i].size = (uint32_t)strlen(files[i].data);
}

int fs_list(char names[][FS_MAX_NAME], int max)
{
    int count = 0;
    for (int i = 0; i < NUM_FILES && count < max; i++, count++)
        strncpy(names[count], files[i].name, FS_MAX_NAME - 1);
    return count;
}

const char *fs_read(const char *name, uint32_t *size_out)
{
    for (int i = 0; i < NUM_FILES; i++) {
        if (strcmp(files[i].name, name) == 0) {
            if (size_out) *size_out = files[i].size;
            return files[i].data;
        }
    }
    return NULL;
}

int fs_exists(const char *name)
{
    for (int i = 0; i < NUM_FILES; i++)
        if (strcmp(files[i].name, name) == 0) return 1;
    return 0;
}
