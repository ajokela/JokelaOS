#ifndef JOKELAOS_KERNEL_IDT_H
#define JOKELAOS_KERNEL_IDT_H

#include <stdint.h>

typedef struct {
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
} registers_t;

typedef void (*irq_handler_fn_t)(void);

void idt_init(void);
void irq_register(uint8_t irq, irq_handler_fn_t handler);
void irq_unmask(uint8_t irq);

#endif
