#ifndef JOKELAOS_KERNEL_SYSCALL_H
#define JOKELAOS_KERNEL_SYSCALL_H

#include "idt.h"

#define SYS_EXIT    0
#define SYS_WRITE   1
#define SYS_GETPID  2
#define SYS_READ    3

void syscall_dispatch(registers_t *regs);

#endif
