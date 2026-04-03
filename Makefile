# =============================================================================
# NovOS Build System
# Requires: i686-elf-gcc, i686-elf-ld, nasm, grub-mkrescue, xorriso
# =============================================================================

# ── Toolchain ─────────────────────────────────────────────────────────────
CC   := i686-elf-gcc
LD   := i686-elf-gcc
NASM := nasm

# ── Flags ─────────────────────────────────────────────────────────────────
CFLAGS  := -std=gnu99 -ffreestanding -O2 -Wall -Wextra \
           -Wno-unused-parameter \
           -Iinclude

# Linker: use GCC as the driver so it can find libgcc (for __udivdi3 etc.)
LDFLAGS := -T boot/linker.ld -ffreestanding -O2 -nostdlib -lgcc

ASFLAGS := -f elf32

# ── Sources ────────────────────────────────────────────────────────────────
ASM_SRCS := boot/boot.asm \
            kernel/gdt_flush.asm \
            kernel/isr_stubs.asm

C_SRCS   := kernel/kernel.c \
            kernel/util.c \
            kernel/gdt.c \
            kernel/idt.c \
            kernel/isr.c \
            kernel/pic.c \
            drivers/vga.c \
            drivers/keyboard.c \
            drivers/timer.c \
            mm/pmm.c \
            mm/paging.c \
            shell/shell.c \
            fs/fs.c

# ── Objects ────────────────────────────────────────────────────────────────
ASM_OBJS := $(ASM_SRCS:.asm=.o)
C_OBJS   := $(C_SRCS:.c=.o)
OBJS     := $(ASM_OBJS) $(C_OBJS)

# ── Targets ────────────────────────────────────────────────────────────────
KERNEL := kernel.bin
ISO    := myos.iso
ISODIR := isodir

.PHONY: all iso run clean

all: $(ISO)

# Assemble .asm → .o
%.o: %.asm
	$(NASM) $(ASFLAGS) $< -o $@

# Compile .c → .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Link the kernel binary
$(KERNEL): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

# Build a bootable ISO with GRUB
iso: $(KERNEL)
	mkdir -p $(ISODIR)/boot/grub
	cp $(KERNEL)           $(ISODIR)/boot/kernel.bin
	cp boot/grub/grub.cfg  $(ISODIR)/boot/grub/grub.cfg
	grub-mkrescue -o $(ISO) $(ISODIR)

$(ISO): iso

# Run in QEMU
run: $(ISO)
	qemu-system-i386 -cdrom $(ISO)

# Run with serial output and monitor
run-debug: $(ISO)
	qemu-system-i386 -cdrom $(ISO) \
	    -serial stdio \
	    -monitor telnet:127.0.0.1:55555,server,nowait

clean:
	rm -f $(OBJS) $(KERNEL) $(ISO)
	rm -rf $(ISODIR)
