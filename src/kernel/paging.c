#include "paging.h"
#include "pmm.h"
#include "mem.h"
#include "serial.h"

#define PAGES_PER_TABLE  1024
#define IDENTITY_MAP_MB  128
#define IDENTITY_TABLES  (IDENTITY_MAP_MB / 4)   /* 32 tables, 4 MB each */

static uint32_t page_directory[1024] __attribute__((aligned(4096)));

void paging_init(void) {
    memset(page_directory, 0, sizeof(page_directory));

    /* Identity-map the first 128 MB (kernel + all usable RAM) */
    for (uint32_t i = 0; i < IDENTITY_TABLES; i++) {
        uint32_t pt_phys = pmm_alloc_frame();
        uint32_t *pt = (uint32_t *)pt_phys;   /* paging not yet on */

        for (uint32_t j = 0; j < PAGES_PER_TABLE; j++) {
            uint32_t addr = (i * PAGES_PER_TABLE + j) * PAGE_SIZE;
            pt[j] = addr | PG_PRESENT | PG_WRITE;
        }

        page_directory[i] = pt_phys | PG_PRESENT | PG_WRITE | PG_USER;
    }

    /* Load page directory into CR3 */
    asm volatile("mov %0, %%cr3" :: "r"(page_directory));

    /* Enable paging: set PG bit (bit 31) in CR0 */
    uint32_t cr0;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000;
    asm volatile("mov %0, %%cr0" :: "r"(cr0));

    serial_printf("[ok] Paging enabled (%u MB identity-mapped)\n",
                  (unsigned)IDENTITY_MAP_MB);
}

void paging_map_page(uint32_t virt, uint32_t phys, uint32_t flags) {
    uint32_t dir_idx = virt >> 22;
    uint32_t tbl_idx = (virt >> 12) & 0x3FF;

    if (!(page_directory[dir_idx] & PG_PRESENT)) {
        uint32_t pt_phys = pmm_alloc_frame();
        memset((void *)pt_phys, 0, PAGE_SIZE);
        page_directory[dir_idx] = pt_phys | PG_PRESENT | PG_WRITE | PG_USER;
    }

    uint32_t *pt = (uint32_t *)(page_directory[dir_idx] & 0xFFFFF000);
    pt[tbl_idx] = (phys & 0xFFFFF000) | (flags & 0xFFF) | PG_PRESENT;

    /* Flush TLB entry */
    asm volatile("invlpg (%0)" :: "r"(virt) : "memory");
}

uint32_t paging_get_directory(void) {
    return (uint32_t)page_directory;
}
