#ifndef JOKELAOS_KERNEL_PAGING_H
#define JOKELAOS_KERNEL_PAGING_H

#include <stdint.h>

#define PG_PRESENT  0x001
#define PG_WRITE    0x002
#define PG_USER     0x004

void     paging_init(void);
void     paging_map_page(uint32_t virt, uint32_t phys, uint32_t flags);
uint32_t paging_get_directory(void);

#endif
