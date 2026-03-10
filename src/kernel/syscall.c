#include "syscall.h"
#include "serial.h"
#include "proc.h"
#include "keyboard.h"

/*
 * Syscall convention (Linux-style int 0x80):
 *   EAX = syscall number
 *   EBX = arg1, ECX = arg2, EDX = arg3, ESI = arg4, EDI = arg5
 *   Return value placed in EAX
 */

static void sys_exit(registers_t *regs) {
    (void)regs;
    proc_exit();
}

static void sys_write(registers_t *regs) {
    uint32_t fd  = regs->ebx;
    const char *buf = (const char *)regs->ecx;
    uint32_t len = regs->edx;

    if (fd != 1) {
        regs->eax = (uint32_t)-1;
        return;
    }

    for (uint32_t i = 0; i < len; i++)
        serial_putchar(buf[i]);

    regs->eax = len;
}

static void sys_getpid(registers_t *regs) {
    regs->eax = proc_current()->pid;
}

static void sys_read(registers_t *regs) {
    uint32_t fd  = regs->ebx;
    char    *buf = (char *)regs->ecx;
    uint32_t len = regs->edx;

    if (fd != 0) {          /* stdin only */
        regs->eax = (uint32_t)-1;
        return;
    }

    /* Non-blocking: return what's available, up to len */
    uint32_t got = 0;
    while (got < len) {
        int c = keyboard_getchar();
        if (c < 0)
            break;
        buf[got++] = (char)c;
    }
    regs->eax = got;
}

#define NUM_SYSCALLS 4

typedef void (*syscall_fn_t)(registers_t *);

static syscall_fn_t syscall_table[NUM_SYSCALLS] = {
    [SYS_EXIT]   = sys_exit,
    [SYS_WRITE]  = sys_write,
    [SYS_GETPID] = sys_getpid,
    [SYS_READ]   = sys_read,
};

void syscall_dispatch(registers_t *regs) {
    uint32_t num = regs->eax;

    if (num >= NUM_SYSCALLS || !syscall_table[num]) {
        serial_printf("[sys] unknown syscall %u\n", (unsigned)num);
        regs->eax = (uint32_t)-1;
        return;
    }

    syscall_table[num](regs);
}
