#include "idt.h"
#include "io.h"
#include "serial.h"
#include "syscall.h"
#include "proc.h"
#include <stdint.h>

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  type_attr;
    uint16_t offset_high;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idtp;

/* ISR stubs (src/boot/isr.asm) */
extern void isr0(void);  extern void isr1(void);  extern void isr2(void);
extern void isr3(void);  extern void isr4(void);  extern void isr5(void);
extern void isr6(void);  extern void isr7(void);  extern void isr8(void);
extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void);
extern void isr15(void); extern void isr16(void); extern void isr17(void);
extern void isr18(void); extern void isr19(void); extern void isr20(void);
extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void);
extern void isr27(void); extern void isr28(void); extern void isr29(void);
extern void isr30(void); extern void isr31(void);
extern void isr128(void);

/* IRQ stubs (src/boot/isr.asm) */
extern void irq0(void);  extern void irq1(void);  extern void irq2(void);
extern void irq3(void);  extern void irq4(void);  extern void irq5(void);
extern void irq6(void);  extern void irq7(void);  extern void irq8(void);
extern void irq9(void);  extern void irq10(void); extern void irq11(void);
extern void irq12(void); extern void irq13(void); extern void irq14(void);
extern void irq15(void);

static void idt_set_entry(int i, uint32_t offset, uint16_t selector,
                           uint8_t type_attr) {
    idt[i].offset_low  = offset & 0xFFFF;
    idt[i].selector    = selector;
    idt[i].zero        = 0;
    idt[i].type_attr   = type_attr;
    idt[i].offset_high = (offset >> 16) & 0xFFFF;
}

static void pic_remap(void) {
    /* ICW1: initialize + ICW4 needed */
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    io_wait();

    /* ICW2: vector offsets */
    outb(0x21, 0x20);      /* Master: IRQ 0-7  -> IDT 32-39 */
    outb(0xA1, 0x28);      /* Slave:  IRQ 8-15 -> IDT 40-47 */
    io_wait();

    /* ICW3: cascade wiring */
    outb(0x21, 0x04);      /* Master: slave on IRQ2 */
    outb(0xA1, 0x02);      /* Slave: cascade identity */
    io_wait();

    /* ICW4: 8086 mode */
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    io_wait();

    /* Mask all IRQs for now */
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}

void idt_init(void) {
    pic_remap();

    /* Exceptions 0-31 — interrupt gate, ring 0, present */
    idt_set_entry(0,  (uint32_t)isr0,  0x08, 0x8E);
    idt_set_entry(1,  (uint32_t)isr1,  0x08, 0x8E);
    idt_set_entry(2,  (uint32_t)isr2,  0x08, 0x8E);
    idt_set_entry(3,  (uint32_t)isr3,  0x08, 0x8E);
    idt_set_entry(4,  (uint32_t)isr4,  0x08, 0x8E);
    idt_set_entry(5,  (uint32_t)isr5,  0x08, 0x8E);
    idt_set_entry(6,  (uint32_t)isr6,  0x08, 0x8E);
    idt_set_entry(7,  (uint32_t)isr7,  0x08, 0x8E);
    idt_set_entry(8,  (uint32_t)isr8,  0x08, 0x8E);
    idt_set_entry(9,  (uint32_t)isr9,  0x08, 0x8E);
    idt_set_entry(10, (uint32_t)isr10, 0x08, 0x8E);
    idt_set_entry(11, (uint32_t)isr11, 0x08, 0x8E);
    idt_set_entry(12, (uint32_t)isr12, 0x08, 0x8E);
    idt_set_entry(13, (uint32_t)isr13, 0x08, 0x8E);
    idt_set_entry(14, (uint32_t)isr14, 0x08, 0x8E);
    idt_set_entry(15, (uint32_t)isr15, 0x08, 0x8E);
    idt_set_entry(16, (uint32_t)isr16, 0x08, 0x8E);
    idt_set_entry(17, (uint32_t)isr17, 0x08, 0x8E);
    idt_set_entry(18, (uint32_t)isr18, 0x08, 0x8E);
    idt_set_entry(19, (uint32_t)isr19, 0x08, 0x8E);
    idt_set_entry(20, (uint32_t)isr20, 0x08, 0x8E);
    idt_set_entry(21, (uint32_t)isr21, 0x08, 0x8E);
    idt_set_entry(22, (uint32_t)isr22, 0x08, 0x8E);
    idt_set_entry(23, (uint32_t)isr23, 0x08, 0x8E);
    idt_set_entry(24, (uint32_t)isr24, 0x08, 0x8E);
    idt_set_entry(25, (uint32_t)isr25, 0x08, 0x8E);
    idt_set_entry(26, (uint32_t)isr26, 0x08, 0x8E);
    idt_set_entry(27, (uint32_t)isr27, 0x08, 0x8E);
    idt_set_entry(28, (uint32_t)isr28, 0x08, 0x8E);
    idt_set_entry(29, (uint32_t)isr29, 0x08, 0x8E);
    idt_set_entry(30, (uint32_t)isr30, 0x08, 0x8E);
    idt_set_entry(31, (uint32_t)isr31, 0x08, 0x8E);

    /* IRQs 0-15 -> IDT 32-47 */
    idt_set_entry(32, (uint32_t)irq0,  0x08, 0x8E);
    idt_set_entry(33, (uint32_t)irq1,  0x08, 0x8E);
    idt_set_entry(34, (uint32_t)irq2,  0x08, 0x8E);
    idt_set_entry(35, (uint32_t)irq3,  0x08, 0x8E);
    idt_set_entry(36, (uint32_t)irq4,  0x08, 0x8E);
    idt_set_entry(37, (uint32_t)irq5,  0x08, 0x8E);
    idt_set_entry(38, (uint32_t)irq6,  0x08, 0x8E);
    idt_set_entry(39, (uint32_t)irq7,  0x08, 0x8E);
    idt_set_entry(40, (uint32_t)irq8,  0x08, 0x8E);
    idt_set_entry(41, (uint32_t)irq9,  0x08, 0x8E);
    idt_set_entry(42, (uint32_t)irq10, 0x08, 0x8E);
    idt_set_entry(43, (uint32_t)irq11, 0x08, 0x8E);
    idt_set_entry(44, (uint32_t)irq12, 0x08, 0x8E);
    idt_set_entry(45, (uint32_t)irq13, 0x08, 0x8E);
    idt_set_entry(46, (uint32_t)irq14, 0x08, 0x8E);
    idt_set_entry(47, (uint32_t)irq15, 0x08, 0x8E);

    /* Syscall gate: int 0x80, DPL=3 so user mode can invoke */
    idt_set_entry(0x80, (uint32_t)isr128, 0x08, 0xEE);

    /* Load IDT */
    idtp.limit = sizeof(idt) - 1;
    idtp.base  = (uint32_t)&idt;
    asm volatile("lidt %0" : : "m"(idtp));
}

/* Exception names for diagnostics */
static const char *exception_names[] = {
    "Division by Zero",         "Debug",
    "Non-Maskable Interrupt",   "Breakpoint",
    "Overflow",                 "Bound Range Exceeded",
    "Invalid Opcode",           "Device Not Available",
    "Double Fault",             "Coprocessor Segment Overrun",
    "Invalid TSS",              "Segment Not Present",
    "Stack-Segment Fault",      "General Protection Fault",
    "Page Fault",               "Reserved",
    "x87 FPU Error",            "Alignment Check",
    "Machine Check",            "SIMD Floating-Point",
    "Virtualization Exception",  "Control Protection",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved",
    "Hypervisor Injection",     "VMM Communication",
    "Security Exception",       "Reserved",
};

void isr_handler(registers_t *regs) {
    if (regs->int_no == 0x80) {
        syscall_dispatch(regs);
        return;
    }

    serial_printf("\n!!! EXCEPTION %u: %s\n",
                  (unsigned)regs->int_no,
                  regs->int_no < 32 ? exception_names[regs->int_no] : "Unknown");
    serial_printf("    err=0x%x  eip=0x%x  cs=0x%x  eflags=0x%x\n",
                  (unsigned)regs->err_code, (unsigned)regs->eip,
                  (unsigned)regs->cs, (unsigned)regs->eflags);
    serial_printf("    eax=0x%x ebx=0x%x ecx=0x%x edx=0x%x\n",
                  (unsigned)regs->eax, (unsigned)regs->ebx,
                  (unsigned)regs->ecx, (unsigned)regs->edx);
    serial_printf("    esp=0x%x ebp=0x%x esi=0x%x edi=0x%x\n",
                  (unsigned)regs->esp, (unsigned)regs->ebp,
                  (unsigned)regs->esi, (unsigned)regs->edi);

    /* Halt on exception */
    for (;;)
        asm volatile("cli; hlt");
}

/* IRQ dispatch table */
static irq_handler_fn_t irq_handlers[16];

void irq_register(uint8_t irq, irq_handler_fn_t handler) {
    if (irq < 16)
        irq_handlers[irq] = handler;
}

void irq_unmask(uint8_t irq) {
    if (irq < 8) {
        outb(0x21, inb(0x21) & ~(1 << irq));
    } else {
        outb(0xA1, inb(0xA1) & ~(1 << (irq - 8)));
        outb(0x21, inb(0x21) & ~(1 << 2));  /* Unmask cascade */
    }
}

static uint32_t sched_ticks;

void irq_handler(registers_t *regs) {
    uint8_t irq = (uint8_t)(regs->int_no - 32);

    /* Call registered handler first (before EOI for level-triggered) */
    if (irq < 16 && irq_handlers[irq])
        irq_handlers[irq]();

    /* Send EOI */
    if (regs->int_no >= 40)
        outb(0xA0, 0x20);
    outb(0x20, 0x20);

    /* Preemptive scheduling: 10 ms time slices */
    if (irq == 0 && ++sched_ticks >= 10) {
        sched_ticks = 0;
        proc_schedule();
    }
}
