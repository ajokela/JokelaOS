#ifndef JOKELAOS_KERNEL_PROC_H
#define JOKELAOS_KERNEL_PROC_H

#include <stdint.h>

#define MAX_PROCS        16
#define KERNEL_STACK_SIZE 4096

typedef enum {
    PROC_UNUSED = 0,
    PROC_READY,
    PROC_RUNNING,
    PROC_DEAD
} proc_state_t;

typedef struct {
    uint32_t     pid;
    proc_state_t state;
    uint32_t     esp;           /* saved kernel stack pointer */
    uint32_t     kernel_stack;  /* base of kernel stack page  */
    uint32_t     user_eip;
    uint32_t     user_esp;
} process_t;

void       proc_init(void);
int        proc_create(uint32_t user_eip, uint32_t user_esp);
process_t *proc_current(void);
process_t *proc_get(int pid);
void       proc_exit(void);
void       proc_switch_to(int pid);
void       proc_schedule(void);

#endif
