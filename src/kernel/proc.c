#include "proc.h"
#include "pmm.h"
#include "paging.h"
#include "gdt.h"
#include "serial.h"
#include "mem.h"

extern void context_switch(uint32_t *old_esp, uint32_t new_esp);

static process_t procs[MAX_PROCS];
static int current_pid;

/* First entry point for a new process — iret to Ring 3 */
static void proc_entry_user(void) {
    process_t *p = proc_current();

    asm volatile(
        "mov $0x23, %%ax\n"
        "mov %%ax, %%ds\n"
        "mov %%ax, %%es\n"
        "mov %%ax, %%fs\n"
        "mov %%ax, %%gs\n"
        "push $0x23\n"          /* SS  */
        "push %0\n"             /* ESP */
        "pushf\n"
        "orl $0x200, (%%esp)\n" /* IF=1 */
        "push $0x1B\n"          /* CS  */
        "push %1\n"             /* EIP */
        "iret\n"
        :
        : "r"(p->user_esp), "r"(p->user_eip)
        : "eax", "memory"
    );
    __builtin_unreachable();
}

void proc_init(void) {
    extern char stack_top;
    memset(procs, 0, sizeof(procs));
    procs[0].pid          = 0;
    procs[0].state        = PROC_RUNNING;
    procs[0].kernel_stack = (uint32_t)&stack_top - KERNEL_STACK_SIZE;
    current_pid           = 0;
    tss_set_kernel_stack((uint32_t)&stack_top);
}

int proc_create(uint32_t user_eip, uint32_t user_esp) {
    int pid = -1;
    for (int i = 1; i < MAX_PROCS; i++) {
        if (procs[i].state == PROC_UNUSED) {
            pid = i;
            break;
        }
    }
    if (pid < 0)
        return -1;

    /* Allocate kernel stack (identity-mapped, so phys == virt) */
    uint32_t kstack = pmm_alloc_frame();

    process_t *p = &procs[pid];
    p->pid          = (uint32_t)pid;
    p->state        = PROC_READY;
    p->kernel_stack = kstack;
    p->user_eip     = user_eip;
    p->user_esp     = user_esp;

    /*
     * Set up the kernel stack so context_switch "returns" into
     * proc_entry_user the first time this process is scheduled.
     *
     * context_switch pops: EDI, ESI, EBX, EBP, then RET.
     */
    uint32_t *sp = (uint32_t *)(kstack + KERNEL_STACK_SIZE);
    *(--sp) = (uint32_t)proc_entry_user;   /* return address */
    *(--sp) = 0;   /* EBP */
    *(--sp) = 0;   /* EBX */
    *(--sp) = 0;   /* ESI */
    *(--sp) = 0;   /* EDI */
    p->esp = (uint32_t)sp;

    return pid;
}

process_t *proc_current(void) {
    return &procs[current_pid];
}

process_t *proc_get(int pid) {
    if (pid < 0 || pid >= MAX_PROCS)
        return 0;
    return &procs[pid];
}

void proc_switch_to(int pid) {
    if (pid < 0 || pid >= MAX_PROCS)
        return;
    if (pid == current_pid)
        return;
    if (procs[pid].state != PROC_READY)
        return;

    process_t *old  = &procs[current_pid];
    process_t *next = &procs[pid];

    if (old->state == PROC_RUNNING)
        old->state = PROC_READY;

    next->state = PROC_RUNNING;

    tss_set_kernel_stack(next->kernel_stack + KERNEL_STACK_SIZE);

    int old_pid = current_pid;
    current_pid = pid;

    context_switch(&procs[old_pid].esp, next->esp);
}

void proc_exit(void) {
    procs[current_pid].state = PROC_DEAD;
    serial_printf("[proc] Process %u exited\n", (unsigned)current_pid);
    proc_switch_to(0);
    for (;;)
        asm volatile("cli; hlt");
}

void proc_schedule(void) {
    /* Round-robin among user processes (skip PID 0 = kernel idle) */
    for (int i = 1; i < MAX_PROCS; i++) {
        int pid = (current_pid + i) % MAX_PROCS;
        if (pid == 0)
            continue;
        if (procs[pid].state == PROC_READY) {
            proc_switch_to(pid);
            return;
        }
    }
}
