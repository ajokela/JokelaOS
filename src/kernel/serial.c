#include "serial.h"
#include "io.h"
#include "idt.h"
#include "keyboard.h"
#include <stdarg.h>
#include <stdint.h>

void serial_init(void) {
    outb(COM1 + 1, 0x00);    /* Disable interrupts */
    outb(COM1 + 3, 0x80);    /* Enable DLAB */
    outb(COM1 + 0, 0x01);    /* Baud divisor lo: 115200 */
    outb(COM1 + 1, 0x00);    /* Baud divisor hi */
    outb(COM1 + 3, 0x03);    /* 8 bits, no parity, 1 stop */
    outb(COM1 + 2, 0xC7);    /* Enable FIFO, clear, 14-byte threshold */
    outb(COM1 + 4, 0x0B);    /* IRQs enabled, RTS/DSR set */
}

static void serial_rx_handler(void) {
    while (inb(COM1 + 5) & 0x01) {
        char c = (char)inb(COM1);
        if (c == '\r')
            c = '\n';
        keyboard_inject(c);
    }
}

void serial_input_init(void) {
    /* Enable receive data available interrupt */
    outb(COM1 + 1, 0x01);
    irq_register(4, serial_rx_handler);
    irq_unmask(4);
}

static int serial_tx_ready(void) {
    return inb(COM1 + 5) & 0x20;
}

void serial_putchar(char c) {
    while (!serial_tx_ready())
        ;
    outb(COM1, (uint8_t)c);
}

void serial_puts(const char *s) {
    while (*s) {
        if (*s == '\n')
            serial_putchar('\r');
        serial_putchar(*s);
        s++;
    }
}

static void print_uint(uint32_t n) {
    char buf[12];
    int i = 0;
    do {
        buf[i++] = '0' + (n % 10);
        n /= 10;
    } while (n > 0);
    while (--i >= 0)
        serial_putchar(buf[i]);
}

static void print_int(int32_t n) {
    if (n < 0) {
        serial_putchar('-');
        print_uint((uint32_t)(-(n + 1)) + 1);
    } else {
        print_uint((uint32_t)n);
    }
}

static void print_hex(uint32_t n) {
    static const char hex[] = "0123456789abcdef";
    char buf[8];
    int i = 0;
    do {
        buf[i++] = hex[n & 0xF];
        n >>= 4;
    } while (n > 0);
    while (--i >= 0)
        serial_putchar(buf[i]);
}

void serial_printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
            case 'd':
                print_int(va_arg(args, int32_t));
                break;
            case 'u':
                print_uint(va_arg(args, uint32_t));
                break;
            case 'x':
                print_hex(va_arg(args, uint32_t));
                break;
            case 'p':
                serial_puts("0x");
                print_hex(va_arg(args, uint32_t));
                break;
            case 's': {
                const char *s = va_arg(args, const char *);
                serial_puts(s ? s : "(null)");
                break;
            }
            case 'c':
                serial_putchar((char)va_arg(args, int));
                break;
            case '%':
                serial_putchar('%');
                break;
            default:
                serial_putchar('%');
                serial_putchar(*fmt);
                break;
            }
        } else {
            if (*fmt == '\n')
                serial_putchar('\r');
            serial_putchar(*fmt);
        }
        fmt++;
    }

    va_end(args);
}
