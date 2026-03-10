#include "serial.h"
#include "gdt.h"
#include "idt.h"
#include "mem.h"
#include "pmm.h"
#include "paging.h"
#include "proc.h"
#include "timer.h"
#include "keyboard.h"
#include "loader.h"
#include "ramfs.h"
#include "shell.h"
#include "user.h"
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
    serial_puts("[ok] GDT loaded (ring 0 + ring 3 + TSS)\n");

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

    /* RAM filesystem (uses bump allocator, must be before PMM) */
    ramfs_init();
    {
        /* Position-independent user program: prints a char 10x then exits */
        uint8_t prog1[] = {
            0xE8,0x00,0x00,0x00,0x00,  /* call next */
            0x5D,                       /* pop ebp */
            0xBE,10,0x00,0x00,0x00,    /* mov esi, 10 */
            0x8D,0x4D,51,              /* lea ecx, [ebp+51] */
            0xB8,0x01,0x00,0x00,0x00,  /* mov eax, 1 (SYS_WRITE) */
            0xBB,0x01,0x00,0x00,0x00,  /* mov ebx, 1 (fd) */
            0xBA,0x01,0x00,0x00,0x00,  /* mov edx, 1 (len) */
            0xCD,0x80,                 /* int 0x80 */
            0xB9,0x00,0x00,0x30,0x00,  /* mov ecx, 0x300000 */
            0x49,                       /* dec ecx */
            0x75,0xFD,                 /* jnz -3 */
            0x4E,                       /* dec esi */
            0x75,0xE1,                 /* jnz .loop */
            0xB8,0x00,0x00,0x00,0x00,  /* mov eax, 0 (SYS_EXIT) */
            0xBB,0x00,0x00,0x00,0x00,  /* mov ebx, 0 */
            0xCD,0x80,                 /* int 0x80 */
            0xEB,0xFE,                 /* jmp $ */
            '1',                       /* char data */
        };

        uint8_t prog2[sizeof(prog1)];
        memcpy(prog2, prog1, sizeof(prog1));
        prog2[sizeof(prog2) - 1] = '2';

        ramfs_create("print1", prog1, sizeof(prog1));
        ramfs_create("print2", prog2, sizeof(prog2));
    }
    serial_printf("[ok] ramfs: %u files\n", 2u);

    /* User accounts */
    user_init();
    user_add("root", "root");
    user_add("guest", "guest");
    serial_puts("[ok] Users: root, guest\n");

    /* PMM + paging after all bump allocations are done */
    pmm_init(mbi_addr);
    paging_init();

    timer_init();
    serial_puts("[ok] PIT timer @ 1000 Hz\n");

    keyboard_init();
    serial_input_init();
    serial_puts("[ok] Keyboard + serial input ready\n");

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

    proc_init();

    /* Shell replaces the idle loop — runs as PID 0 */
    shell_run();
}
