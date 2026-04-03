#include "../include/shell.h"
#include "../include/vga.h"
#include "../include/keyboard.h"
#include "../include/timer.h"
#include "../include/pmm.h"
#include "../include/fs.h"
#include "../include/kernel.h"

/* ── Configuration ──────────────────────────────────────────────────────── */

#define PROMPT       "novos> "
#define CMD_MAX      256
#define HISTORY_MAX  32

/* ── Command history ────────────────────────────────────────────────────── */

static char history[HISTORY_MAX][CMD_MAX];
static int  history_len = 0;   /* total entries ever added (wraps at HISTORY_MAX) */
static int  history_pos = 0;   /* current navigation position */

static void history_push(const char *line)
{
    if (!*line) return;
    /* Skip duplicate of most recent entry */
    if (history_len > 0 &&
        strcmp(history[(history_len - 1) % HISTORY_MAX], line) == 0) {
        history_pos = history_len;
        return;
    }
    strncpy(history[history_len % HISTORY_MAX], line, CMD_MAX - 1);
    history_len++;
    history_pos = history_len;
}

/* ── Prompt ─────────────────────────────────────────────────────────────── */

static void print_prompt(void)
{
    vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_puts(PROMPT);
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

/* ── Line editor (supports backspace and history navigation) ────────────── */

static void line_clear(int pos)
{
    for (int i = 0; i < pos; i++) vga_putchar('\b');
}

static int read_line(char *buf, int max)
{
    int pos = 0;
    buf[0] = '\0';

    while (1) {
        char c = keyboard_getchar();

        if (c == '\n') {
            buf[pos] = '\0';
            return pos;
        }

        if (c == '\b') {
            if (pos > 0) { pos--; buf[pos] = '\0'; vga_putchar('\b'); }
            continue;
        }

        if (c == KEY_SPECIAL_UP) {
            if (history_len > 0 && history_pos > 0) {
                history_pos--;
                line_clear(pos);
                strncpy(buf, history[history_pos % HISTORY_MAX], (size_t)(max - 1));
                pos = (int)strlen(buf);
                vga_puts(buf);
            }
            continue;
        }

        if (c == KEY_SPECIAL_DOWN) {
            if (history_pos < history_len) {
                history_pos++;
                line_clear(pos);
                if (history_pos == history_len) {
                    buf[0] = '\0'; pos = 0;
                } else {
                    strncpy(buf, history[history_pos % HISTORY_MAX], (size_t)(max - 1));
                    pos = (int)strlen(buf);
                    vga_puts(buf);
                }
            }
            continue;
        }

        /* Ignore other special / non-printable keys */
        if ((unsigned char)c < 32 || (unsigned char)c > 126) continue;

        if (pos < max - 1) {
            buf[pos++] = c;
            buf[pos]   = '\0';
            vga_putchar(c);
        }
    }
}

/* ── Built-in commands ──────────────────────────────────────────────────── */

static void cmd_help(void)
{
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_puts("\nNovOS Shell — available commands:\n\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  help     ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Show this help message\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  clear    ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Clear the screen\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  echo     ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Print text  (e.g.  echo Hello, world!)\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  reboot   ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Reboot the system\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  meminfo  ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Show physical memory statistics\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  uptime   ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Show how long the system has been running\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  uname    ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Print system information\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  ls       ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("List files in the filesystem\n");
    vga_set_color(VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_puts("  cat      ");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Print a file  (e.g.  cat README.txt)\n");
    vga_puts("\n");
    vga_set_color(VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
    vga_puts("  UP/DOWN arrows navigate command history.\n\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

static void cmd_echo(const char *args)
{
    vga_puts(args);
    vga_putchar('\n');
}

static void cmd_reboot(void)
{
    vga_puts("\nRebooting...\n");
    /* Pulse the reset line via the PS/2 controller */
    uint8_t tmp;
    do { tmp = inb(0x64); } while (tmp & 0x02);
    outb(0x64, 0xFE);
    /* Fallback: triple fault */
    __asm__ volatile ("cli; hlt");
}

static void cmd_meminfo(void)
{
    char buf[16];
    uint32_t total = pmm_get_total() / 1024;
    uint32_t used  = pmm_get_used()  / 1024;
    uint32_t free_ = pmm_get_free()  / 1024;

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_puts("\nPhysical Memory:\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);

    vga_puts("  Total : "); utoa(total, buf, 10); vga_puts(buf); vga_puts(" KiB\n");
    vga_puts("  Used  : "); utoa(used,  buf, 10); vga_puts(buf); vga_puts(" KiB\n");
    vga_puts("  Free  : "); utoa(free_, buf, 10); vga_puts(buf); vga_puts(" KiB\n\n");
}

static void cmd_uptime(void)
{
    uint32_t s  = timer_get_ticks() / 1000;
    uint32_t h  = s / 3600; s -= h * 3600;
    uint32_t m  = s / 60;   s -= m * 60;
    char buf[16];

    vga_puts("\nUptime: ");
    utoa(h, buf, 10); vga_puts(buf); vga_puts("h ");
    utoa(m, buf, 10); vga_puts(buf); vga_puts("m ");
    utoa(s, buf, 10); vga_puts(buf); vga_puts("s\n\n");
}

static void cmd_uname(void)
{
    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_puts("\nNovOS v1.0.0  i686  Protected Mode\n");
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    vga_puts("Kernel build: " __DATE__ "  " __TIME__ "\n");
    vga_puts("Architecture: i686 (x86 32-bit)\n");
    vga_puts("Compiler    : i686-elf-gcc\n\n");
}

static void cmd_ls(void)
{
    char names[FS_MAX_FILES][FS_MAX_NAME];
    int  count = fs_list(names, FS_MAX_FILES);

    vga_set_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_puts("\n  Name                  Size\n");
    vga_puts("  --------------------  --------\n");

    for (int i = 0; i < count; i++) {
        uint32_t sz = 0;
        fs_read(names[i], &sz);
        char buf[16];

        vga_set_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
        vga_puts("  ");
        vga_puts(names[i]);

        /* Pad filename column to 22 chars */
        int pad = 22 - (int)strlen(names[i]);
        for (int j = 0; j < pad; j++) vga_putchar(' ');

        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        utoa(sz, buf, 10);
        vga_puts(buf);
        vga_puts(" B\n");
    }
    vga_putchar('\n');
    vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
}

static void cmd_cat(const char *filename)
{
    if (!filename || !*filename) {
        vga_puts("Usage: cat <filename>\n");
        return;
    }

    uint32_t    size = 0;
    const char *data = fs_read(filename, &size);

    if (!data) {
        vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_puts("cat: ");
        vga_puts(filename);
        vga_puts(": No such file\n");
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        return;
    }

    vga_putchar('\n');
    vga_puts(data);
    if (size > 0 && data[size - 1] != '\n') vga_putchar('\n');
    vga_putchar('\n');
}

/* ── Command dispatcher ─────────────────────────────────────────────────── */

static void dispatch(const char *cmdline)
{
    /* Skip leading whitespace */
    while (*cmdline == ' ') cmdline++;
    if (!*cmdline) return;

    history_push(cmdline);

    /* Split into command + args */
    char cmd[CMD_MAX];
    int  i = 0;
    while (cmdline[i] && cmdline[i] != ' ') { cmd[i] = cmdline[i]; i++; }
    cmd[i] = '\0';

    const char *args = cmdline[i] ? cmdline + i + 1 : "";
    while (*args == ' ') args++;   /* trim args leading spaces */

    vga_putchar('\n');

    if      (strcmp(cmd, "help")    == 0) cmd_help();
    else if (strcmp(cmd, "clear")   == 0) vga_clear();
    else if (strcmp(cmd, "echo")    == 0) cmd_echo(args);
    else if (strcmp(cmd, "reboot")  == 0) cmd_reboot();
    else if (strcmp(cmd, "meminfo") == 0) cmd_meminfo();
    else if (strcmp(cmd, "uptime")  == 0) cmd_uptime();
    else if (strcmp(cmd, "uname")   == 0) cmd_uname();
    else if (strcmp(cmd, "ls")      == 0) cmd_ls();
    else if (strcmp(cmd, "cat")     == 0) cmd_cat(args);
    else {
        vga_set_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_puts("Unknown command: '");
        vga_puts(cmd);
        vga_puts("'  (type 'help' for a list)\n");
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
}

/* ── Public API ─────────────────────────────────────────────────────────── */

void shell_init(void)
{
    history_len = 0;
    history_pos = 0;
}

void shell_run(void)
{
    char buf[CMD_MAX];
    for (;;) {
        print_prompt();
        read_line(buf, CMD_MAX);
        dispatch(buf);
        vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
    }
}
