#ifndef JOKELAOS_KERNEL_SERIAL_H
#define JOKELAOS_KERNEL_SERIAL_H

#define COM1 0x3F8

void serial_init(void);
void serial_input_init(void);
void serial_putchar(char c);
void serial_puts(const char *s);
void serial_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif
