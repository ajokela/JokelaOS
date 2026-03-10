#include "serial.h"
#include "gdt.h"
#include "idt.h"
#include "mem.h"
#include "timer.h"
#include "drivers/pci.h"
#include "drivers/rtl8139.h"
#include "net/net.h"
#include "net/icmp.h"
#include <stdint.h>

void kmain(uint32_t magic, uint32_t mbi_addr) {
    serial_init();

    serial_puts("\n");
    serial_puts("==============================\n");
    serial_puts("  JokelaOS v0.1\n");
    serial_puts("==============================\n");
    serial_puts("\n");

    gdt_init();
    serial_puts("[ok] GDT loaded\n");

    idt_init();
    serial_puts("[ok] IDT loaded, PIC remapped\n");

    if (magic == 0x2BADB002) {
        serial_puts("[ok] Multiboot confirmed\n");
    } else {
        serial_printf("[!!] Bad magic: 0x%x\n", (unsigned)magic);
    }

    serial_printf("[ok] Multiboot info at 0x%x\n", (unsigned)mbi_addr);

    mem_init();
    serial_puts("[ok] Bump allocator ready\n");

    serial_puts("\n");
    pci_enumerate();
    serial_puts("\n");

    rtl8139_init();
    serial_puts("\n");

    timer_init();
    serial_puts("[ok] PIT timer @ 1000 Hz\n");

    net_init();

    /* All init done — enable interrupts */
    asm volatile("sti");
    serial_puts("\nJokelaOS is alive.\n\n");

    /* Wait for ARP reply from gateway */
    timer_wait(100);

    /* Ping 10.1.1.1 */
    uint32_t target = IP_ADDR(10, 1, 1, 1);
    serial_puts("[ping] Pinging ");
    net_print_ip(target);
    serial_puts("...\n");

    for (int i = 0; i < 4; i++) {
        ping_send(target);
        timer_wait(1000);
    }

    serial_puts("\nDone. Halting.\n");
    for (;;)
        asm volatile("hlt");
}
