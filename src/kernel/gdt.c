#include "gdt.h"
#include <stdint.h>

struct gdt_entry {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  granularity;
    uint8_t  base_high;
} __attribute__((packed));

struct gdt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

typedef struct {
    uint32_t prev_tss;
    uint32_t esp0;
    uint32_t ss0;
    uint32_t esp1, ss1;
    uint32_t esp2, ss2;
    uint32_t cr3;
    uint32_t eip, eflags;
    uint32_t eax, ecx, edx, ebx;
    uint32_t esp, ebp, esi, edi;
    uint32_t es, cs, ss, ds, fs, gs;
    uint32_t ldt;
    uint16_t trap;
    uint16_t iomap_base;
} __attribute__((packed)) tss_entry_t;

static struct gdt_entry gdt[6];
static struct gdt_ptr gp;
static tss_entry_t tss;

static void gdt_set_entry(int i, uint32_t base, uint32_t limit,
                           uint8_t access, uint8_t gran) {
    gdt[i].limit_low   = limit & 0xFFFF;
    gdt[i].base_low    = base & 0xFFFF;
    gdt[i].base_mid    = (base >> 16) & 0xFF;
    gdt[i].access      = access;
    gdt[i].granularity = ((limit >> 16) & 0x0F) | (gran & 0xF0);
    gdt[i].base_high   = (base >> 24) & 0xFF;
}

void gdt_init(void) {
    gp.limit = sizeof(gdt) - 1;
    gp.base  = (uint32_t)&gdt;

    gdt_set_entry(0, 0, 0, 0, 0);                  /* Null segment */
    gdt_set_entry(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);   /* Kernel code 0x08 */
    gdt_set_entry(2, 0, 0xFFFFFFFF, 0x92, 0xCF);   /* Kernel data 0x10 */
    gdt_set_entry(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);   /* User code   0x18 */
    gdt_set_entry(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);   /* User data   0x20 */

    /* TSS descriptor (entry 5, selector 0x28) */
    uint32_t tss_base  = (uint32_t)&tss;
    uint32_t tss_limit = sizeof(tss) - 1;
    gdt_set_entry(5, tss_base, tss_limit, 0x89, 0x00);

    /* Initialize TSS */
    for (uint32_t i = 0; i < sizeof(tss); i++)
        ((uint8_t *)&tss)[i] = 0;
    tss.ss0 = 0x10;                /* Kernel data segment */
    tss.iomap_base = sizeof(tss);  /* No I/O bitmap */

    /* Load GDT */
    asm volatile(
        "lgdt %0\n"
        "mov $0x10, %%ax\n"
        "mov %%ax, %%ds\n"
        "mov %%ax, %%es\n"
        "mov %%ax, %%fs\n"
        "mov %%ax, %%gs\n"
        "mov %%ax, %%ss\n"
        "pushl $0x08\n"
        "pushl $1f\n"
        "lret\n"
        "1:\n"
        : : "m"(gp) : "eax", "memory"
    );

    /* Load TSS */
    asm volatile("ltr %%ax" : : "a"((uint16_t)0x28));
}

void tss_set_kernel_stack(uint32_t esp0) {
    tss.esp0 = esp0;
}
