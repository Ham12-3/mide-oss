#include "../include/pmm.h"
#include "../include/kernel.h"

/*
 * Bitmap physical memory manager.
 *
 * Each bit in pmm_bitmap represents one 4 KiB page frame.
 * Bit = 1  →  frame is in use (or reserved).
 * Bit = 0  →  frame is free.
 *
 * The bitmap itself lives in the kernel BSS.  We support up to 512 MiB of RAM
 * (128 K frames → 16 KiB bitmap), which is plenty for a minimal kernel.
 */

#define MAX_FRAMES   (512 * 1024 * 1024 / PAGE_SIZE)   /* 131 072 frames */
#define BITMAP_BYTES (MAX_FRAMES / 8)                   /* 16 384 bytes   */

/* Reserve 4 MiB of address space at the start as always-used kernel area */
#define KERNEL_RESERVED_FRAMES  (4 * 1024 * 1024 / PAGE_SIZE)

static uint8_t  bitmap[BITMAP_BYTES];
static uint32_t total_frames = 0;
static uint32_t used_frames  = 0;

/* ── Bit manipulation ───────────────────────────────────────────────────── */

static inline void set_bit(uint32_t frame)
{
    bitmap[frame >> 3] |= (uint8_t)(1u << (frame & 7));
}

static inline void clr_bit(uint32_t frame)
{
    bitmap[frame >> 3] &= (uint8_t)~(1u << (frame & 7));
}

static inline int test_bit(uint32_t frame)
{
    return bitmap[frame >> 3] & (1u << (frame & 7));
}

/* Find the first free (0-bit) frame; returns -1 if none. */
static int first_free(void)
{
    for (uint32_t i = 0; i < total_frames; i++)
        if (!test_bit(i)) return (int)i;
    return -1;
}

/* ── Initialisation ─────────────────────────────────────────────────────── */

void pmm_init(multiboot_info_t *mbi)
{
    /* Default: assume 32 MiB if no multiboot map */
    uint32_t ram_bytes = 32u * 1024 * 1024;

    if (mbi && (mbi->flags & (1 << 0)))
        ram_bytes = (mbi->mem_upper + 1024u) * 1024u;

    total_frames = ram_bytes / PAGE_SIZE;
    if (total_frames > MAX_FRAMES) total_frames = MAX_FRAMES;

    /* Start with everything marked as used */
    memset(bitmap, 0xFF, BITMAP_BYTES);
    used_frames = total_frames;

    /* Free regions reported as type=1 (usable) by the firmware */
    if (mbi && (mbi->flags & (1 << 6))) {
        multiboot_mmap_entry_t *entry =
            (multiboot_mmap_entry_t *)mbi->mmap_addr;
        uint32_t end_addr = mbi->mmap_addr + mbi->mmap_length;

        while ((uint32_t)entry < end_addr) {
            if (entry->type == 1) {
                /* Only handle memory within our 32-bit frame range */
                uint64_t base = entry->addr;
                uint64_t len  = entry->len;
                if (base < (uint64_t)total_frames * PAGE_SIZE) {
                    uint32_t frame_start = (uint32_t)(base / PAGE_SIZE);
                    uint32_t frame_count = (uint32_t)(len  / PAGE_SIZE);
                    for (uint32_t f = frame_start;
                         f < frame_start + frame_count && f < total_frames; f++) {
                        if (test_bit(f)) {
                            clr_bit(f);
                            used_frames--;
                        }
                    }
                }
            }
            entry = (multiboot_mmap_entry_t *)
                        ((uint32_t)entry + entry->size + sizeof(entry->size));
        }
    }

    /* Always reserve the first 4 MiB (BIOS, kernel, page tables, etc.) */
    for (uint32_t f = 0; f < KERNEL_RESERVED_FRAMES && f < total_frames; f++) {
        if (!test_bit(f)) {
            set_bit(f);
            used_frames++;
        }
    }
}

/* ── Alloc / free ───────────────────────────────────────────────────────── */

void *pmm_alloc(void)
{
    int frame = first_free();
    if (frame < 0) return NULL;

    set_bit((uint32_t)frame);
    used_frames++;
    return (void *)((uint32_t)frame * PAGE_SIZE);
}

void pmm_free(void *addr)
{
    uint32_t frame = (uint32_t)addr / PAGE_SIZE;
    if (frame < total_frames && test_bit(frame)) {
        clr_bit(frame);
        used_frames--;
    }
}

/* ── Statistics ─────────────────────────────────────────────────────────── */

uint32_t pmm_get_total(void) { return total_frames * PAGE_SIZE; }
uint32_t pmm_get_used(void)  { return used_frames  * PAGE_SIZE; }
uint32_t pmm_get_free(void)  { return (total_frames - used_frames) * PAGE_SIZE; }
