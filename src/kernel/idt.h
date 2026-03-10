#ifndef JOKELAOS_KERNEL_IDT_H
#define JOKELAOS_KERNEL_IDT_H

#include <stdint.h>

typedef void (*irq_handler_fn_t)(void);

void idt_init(void);
void irq_register(uint8_t irq, irq_handler_fn_t handler);
void irq_unmask(uint8_t irq);

#endif
