#ifndef JOKELAOS_KERNEL_MEM_H
#define JOKELAOS_KERNEL_MEM_H

#include <stdint.h>
#include <stddef.h>

void  mem_init(void);
void *kmalloc(uint32_t size);
void *kmalloc_aligned(uint32_t size, uint32_t alignment);
uint32_t mem_used(void);
uint32_t mem_heap_end(void);

void *memcpy(void *dest, const void *src, size_t n);
void *memset(void *dest, int c, size_t n);

#endif
