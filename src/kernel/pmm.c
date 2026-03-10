#include "pmm.h"
#include "mem.h"
#include "serial.h"

/*
 * Bitmap page frame allocator.
 * 1 bit per 4 KB frame.  bit = 0 → free,  bit = 1 → used.
 * 8 KB bitmap covers up to 256 MB of physical RAM.
 */

#define MAX_FRAMES  (256 * 1024 * 1024 / PAGE_SIZE)   /* 65536 */
#define BITMAP_SIZE (MAX_FRAMES / 8)                   /* 8192 bytes */

static uint8_t  bitmap[BITMAP_SIZE];
static uint32_t total_frames;

/* ---- helpers ---- */

static inline void frame_set(uint32_t frame) {
    bitmap[frame / 8] |= (1 << (frame % 8));
}

static inline void frame_clear(uint32_t frame) {
    bitmap[frame / 8] &= ~(1 << (frame % 8));
}

static inline int frame_test(uint32_t frame) {
    return bitmap[frame / 8] & (1 << (frame % 8));
}

/* ---- Multiboot memory map structures ---- */

typedef struct {
    uint32_t size;        /* size of this entry (not counting this field) */
    uint64_t base_addr;
    uint64_t length;
    uint32_t type;        /* 1 = available */
} __attribute__((packed)) mboot_mmap_entry_t;

typedef struct {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    uint32_t syms[4];
    uint32_t mmap_length;
    uint32_t mmap_addr;
} __attribute__((packed)) multiboot_info_t;

/* ---- API ---- */

void pmm_init(uint32_t mbi_addr) {
    /* Start with all frames marked used */
    memset(bitmap, 0xFF, BITMAP_SIZE);
    total_frames = 0;

    multiboot_info_t *mbi = (multiboot_info_t *)mbi_addr;

    /* Bit 6 of flags means mmap fields are valid */
    if (!(mbi->flags & (1 << 6))) {
        serial_puts("[!!] No multiboot memory map!\n");
        return;
    }

    serial_puts("[pmm] Memory map:\n");

    uint32_t mmap_end = mbi->mmap_addr + mbi->mmap_length;
    uint32_t addr = mbi->mmap_addr;

    while (addr < mmap_end) {
        mboot_mmap_entry_t *entry = (mboot_mmap_entry_t *)addr;

        uint32_t base_lo = (uint32_t)entry->base_addr;
        uint32_t len_lo  = (uint32_t)entry->length;

        serial_printf("  %x  len %x  type %u\n",
                      (unsigned)base_lo, (unsigned)len_lo,
                      (unsigned)entry->type);

        if (entry->type == 1 && entry->base_addr < 0x10000000ULL) {
            /* Available region — free the frames within it */
            uint64_t region_end = entry->base_addr + entry->length;
            if (region_end > 0x10000000ULL)
                region_end = 0x10000000ULL;   /* cap at 256 MB */

            uint32_t first = (uint32_t)((entry->base_addr + PAGE_SIZE - 1) / PAGE_SIZE);
            uint32_t last  = (uint32_t)(region_end / PAGE_SIZE);

            for (uint32_t f = first; f < last && f < MAX_FRAMES; f++) {
                frame_clear(f);
                total_frames++;
            }
        }

        addr += entry->size + 4;   /* size field doesn't count itself */
    }

    /*
     * Reserve everything from frame 0 up to the end of the bump heap.
     * This covers: real-mode IVT/BDA, kernel image, bump allocations.
     */
    uint32_t reserved_end = mem_heap_end();
    uint32_t reserved_frames = (reserved_end + PAGE_SIZE - 1) / PAGE_SIZE;

    for (uint32_t f = 0; f < reserved_frames && f < MAX_FRAMES; f++) {
        if (!frame_test(f)) {
            frame_set(f);
            total_frames--;
        }
    }

    serial_printf("[pmm] %u frames free (%u MB)\n",
                  (unsigned)total_frames,
                  (unsigned)(total_frames * PAGE_SIZE / (1024 * 1024)));
}

uint32_t pmm_alloc_frame(void) {
    for (uint32_t i = 0; i < BITMAP_SIZE; i++) {
        if (bitmap[i] == 0xFF)
            continue;
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (!(bitmap[i] & (1 << bit))) {
                uint32_t frame = i * 8 + bit;
                frame_set(frame);
                total_frames--;
                return frame * PAGE_SIZE;
            }
        }
    }
    return 0;   /* out of memory */
}

void pmm_free_frame(uint32_t phys_addr) {
    uint32_t frame = phys_addr / PAGE_SIZE;
    if (frame < MAX_FRAMES && frame_test(frame)) {
        frame_clear(frame);
        total_frames++;
    }
}

uint32_t pmm_free_count(void) {
    return total_frames;
}
