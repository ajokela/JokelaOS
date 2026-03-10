#ifndef JOKELAOS_KERNEL_TIMER_H
#define JOKELAOS_KERNEL_TIMER_H

#include <stdint.h>

void     timer_init(void);
uint32_t timer_ticks(void);    /* milliseconds since boot */
void     timer_wait(uint32_t ms);

#endif
