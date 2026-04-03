# NovOS

A minimal bare-metal operating system kernel written in C and x86 assembly.

```
  _   _               ___  ____
 | \ | | _____   __ / _ \/ ___|
 |  \| |/ _ \ \ / // | | \___ \
 | |\  | (_) \ V / | |_| |___) |
 |_| \_|\___/ \_/   \___/|____/

       NovOS v1.0.0  |  Minimal Bare-Metal Operating System
       i686 Protected Mode  |  Built with i686-elf-gcc
```

---

## Features

| Component | Details |
|---|---|
| **Bootloader** | NASM multiboot-compliant, GRUB-loaded |
| **GDT** | 5 descriptors — null, kernel code/data, user code/data |
| **IDT** | All 32 CPU exceptions + 16 hardware IRQs |
| **PIC** | Remapped to vectors 32–47 |
| **VGA** | 80×25 text mode, 16 colours, scrolling, blinking cursor |
| **Keyboard** | PS/2 IRQ-driven, scancode set 1, Shift/CapsLock/arrows |
| **Timer** | PIT at 1 000 Hz, millisecond `timer_wait` |
| **PMM** | Bitmap allocator, supports up to 512 MiB |
| **Paging** | Identity-mapped first 8 MiB, CR0.PG enabled |
| **Shell** | 9 built-in commands, 32-entry command history |
| **Filesystem** | In-memory read-only RAMFS with 5 hardcoded files |

---

## Project Structure

```
/
├── boot/
│   ├── boot.asm        Multiboot entry point, stack setup
│   ├── linker.ld       Places kernel at 1 MiB
│   └── grub/
│       └── grub.cfg    GRUB menu configuration
│
├── kernel/
│   ├── kernel.c        kernel_main — init sequence and splash screen
│   ├── util.c          String, memory, kprintf, kpanic
│   ├── gdt.c / gdt_flush.asm  GDT setup and lgdt + segment reload
│   ├── idt.c           IDT gate configuration
│   ├── isr.c           Exception/IRQ C-level dispatch
│   ├── isr_stubs.asm   32 exception stubs + 16 IRQ stubs
│   └── pic.c           8259A PIC remapping and EOI
│
├── drivers/
│   ├── vga.c           VGA text-mode driver
│   ├── keyboard.c      PS/2 keyboard (IRQ1, extended keys)
│   └── timer.c         PIT channel 0 (IRQ0)
│
├── mm/
│   ├── pmm.c           Bitmap physical frame allocator
│   └── paging.c        Page directory/table, CR3 load, CR0.PG
│
├── shell/
│   └── shell.c         Interactive shell, line editor, commands
│
├── fs/
│   └── fs.c            In-memory RAMFS (read-only, 5 files)
│
├── include/            All header files
│   ├── kernel.h        I/O helpers, string prototypes, kprintf
│   ├── multiboot.h     Multiboot information structure
│   ├── vga.h, keyboard.h, timer.h
│   ├── gdt.h, idt.h, isr.h, pic.h
│   ├── pmm.h, paging.h
│   └── shell.h, fs.h
│
└── Makefile            Cross-compile, link, and build ISO
```

---

## Dependencies

### Cross-compiler — i686-elf-gcc

The kernel **must** be compiled with a bare-metal cross-compiler targeting
`i686-elf`, not the host system GCC.

#### Build from source (recommended)

```bash
# Prerequisites
sudo apt install build-essential bison flex libgmp-dev \
                 libmpc-dev libmpfr-dev texinfo libisl-dev

export PREFIX="$HOME/opt/cross"
export TARGET=i686-elf
export PATH="$PREFIX/bin:$PATH"

# Build binutils
wget https://ftp.gnu.org/gnu/binutils/binutils-2.41.tar.xz
tar xf binutils-2.41.tar.xz
mkdir build-binutils && cd build-binutils
../binutils-2.41/configure --target=$TARGET --prefix=$PREFIX \
    --with-sysroot --disable-nls --disable-werror
make -j$(nproc) && make install && cd ..

# Build GCC
wget https://ftp.gnu.org/gnu/gcc/gcc-13.2.0/gcc-13.2.0.tar.xz
tar xf gcc-13.2.0.tar.xz
mkdir build-gcc && cd build-gcc
../gcc-13.2.0/configure --target=$TARGET --prefix=$PREFIX \
    --disable-nls --enable-languages=c,c++ --without-headers
make -j$(nproc) all-gcc all-target-libgcc
make install-gcc install-target-libgcc
cd ..
```

Verify: `i686-elf-gcc --version`

### Other tools

```bash
sudo apt install nasm qemu-system-x86 xorriso grub-pc-bin grub-common mtools
```

| Tool | Purpose |
|---|---|
| `nasm` | Assembles `boot.asm`, `gdt_flush.asm`, `isr_stubs.asm` |
| `qemu-system-i386` | Emulates the OS |
| `xorriso` | Creates ISO images |
| `grub-mkrescue` | Packages GRUB + kernel into a bootable ISO |
| `mtools` | Required internally by `grub-mkrescue` |

---

## Building

```bash
# Build everything (compiles, links, creates ISO)
make

# Or step by step
make kernel.bin   # just the ELF kernel
make iso          # wrap in a bootable ISO
```

The Makefile expects `i686-elf-gcc` and `nasm` to be in your `PATH`.
If your cross-compiler has a different prefix, set `CC` at the top of the
Makefile.

---

## Running

```bash
# Standard QEMU run
make run

# Equivalent manual invocation
qemu-system-i386 -cdrom myos.iso

# With QEMU monitor over telnet for debugging
make run-debug
```

You should see the NovOS splash screen, a boot status checklist, and then the
shell prompt `novos> `.

---

## Shell Commands

| Command | Description |
|---|---|
| `help` | List available commands |
| `clear` | Clear the screen |
| `echo <text>` | Print text to the screen |
| `reboot` | Reboot the machine via the PS/2 reset line |
| `meminfo` | Show total / used / free physical memory |
| `uptime` | Show hours, minutes, seconds since boot |
| `uname` | Print OS name, version, and build info |
| `ls` | List files in the RAMFS with sizes |
| `cat <file>` | Print a file's contents |

Use **↑ / ↓** arrow keys to navigate command history (32 entries).

---

## How It Boots

1. BIOS loads GRUB from the ISO.
2. GRUB reads `grub.cfg`, finds the `multiboot` kernel entry, loads `kernel.bin`
   into memory at 1 MiB, and jumps to `_start`.
3. `_start` (`boot/boot.asm`) sets up a 16 KiB stack, then calls `kernel_main`
   passing the multiboot magic and info pointer.
4. `kernel_main` initialises: GDT → IDT → PIC → PIT → keyboard → PMM → paging
   → RAMFS, enables hardware interrupts (`sti`), and calls `shell_run`.
5. The shell loops forever, reading lines from the PS/2 keyboard and dispatching
   them to the appropriate command handler.

---

## Architecture Notes

- **No standard library** — every string function (`strlen`, `memset`, …) and
  formatted output (`kprintf`) is implemented from scratch in `kernel/util.c`.
- **Interrupt flow**: CPU → IDT gate → NASM stub (save registers) → C handler
  (`isr_handler` / `irq_handler`) → registered callback → EOI → `iret`.
- **Memory**: the PMM bitmap lives in BSS. The page tables are statically
  allocated, aligned to 4 KiB, also in BSS. After `paging_init` the physical
  and virtual addresses of all kernel data are identical (identity mapping).

---

## Licence

MIT — also readable inside the OS itself: `cat LICENSE.txt`.
