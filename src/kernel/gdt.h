#ifndef JOKELAOS_KERNEL_GDT_H
#define JOKELAOS_KERNEL_GDT_H

#include <stdint.h>

void gdt_init(void);
void tss_set_kernel_stack(uint32_t esp0);

#endif
