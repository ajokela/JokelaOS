#include "mem.h"
#include <stddef.h>

extern char _kernel_end;

static uint32_t heap_start;
static uint32_t heap_ptr;

void mem_init(void) {
    /* Start heap at next page boundary after kernel */
    heap_start = ((uint32_t)&_kernel_end + 0xFFF) & ~0xFFF;
    heap_ptr = heap_start;
}

void *kmalloc(uint32_t size) {
    /* 16-byte aligned */
    heap_ptr = (heap_ptr + 0xF) & ~0xF;
    void *p = (void *)heap_ptr;
    heap_ptr += size;
    return p;
}

void *kmalloc_aligned(uint32_t size, uint32_t alignment) {
    heap_ptr = (heap_ptr + alignment - 1) & ~(alignment - 1);
    void *p = (void *)heap_ptr;
    heap_ptr += size;
    return p;
}

uint32_t mem_used(void) {
    return heap_ptr - heap_start;
}

uint32_t mem_heap_end(void) {
    return heap_ptr;
}

void *memcpy(void *dest, const void *src, size_t n) {
    uint8_t *d = dest;
    const uint8_t *s = src;
    while (n--)
        *d++ = *s++;
    return dest;
}

void *memset(void *dest, int c, size_t n) {
    uint8_t *d = dest;
    while (n--)
        *d++ = (uint8_t)c;
    return dest;
}
