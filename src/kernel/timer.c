#include "timer.h"
#include "io.h"
#include "idt.h"

static volatile uint32_t ticks;

static void timer_tick(void) {
    ticks++;
}

void timer_init(void) {
    ticks = 0;

    /* PIT channel 0: ~1000 Hz (1 ms per tick)
       1193182 / 1193 ≈ 1000.15 Hz */
    uint16_t divisor = 1193;
    outb(0x43, 0x36);                   /* Channel 0, lobyte/hibyte, mode 3 */
    outb(0x40, divisor & 0xFF);
    outb(0x40, (divisor >> 8) & 0xFF);

    irq_register(0, timer_tick);
    irq_unmask(0);
}

uint32_t timer_ticks(void) {
    return ticks;
}

void timer_wait(uint32_t ms) {
    uint32_t target = ticks + ms;
    while (ticks < target)
        asm volatile("hlt");
}
