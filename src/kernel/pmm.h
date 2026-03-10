#ifndef JOKELAOS_KERNEL_PMM_H
#define JOKELAOS_KERNEL_PMM_H

#include <stdint.h>

#define PAGE_SIZE 4096

void     pmm_init(uint32_t mbi_addr);
uint32_t pmm_alloc_frame(void);
void     pmm_free_frame(uint32_t phys_addr);
uint32_t pmm_free_count(void);

#endif
