#ifndef JOKELAOS_KERNEL_KEYBOARD_H
#define JOKELAOS_KERNEL_KEYBOARD_H

#include <stdint.h>

#define KB_BUF_SIZE 256

void    keyboard_init(void);
int     keyboard_getchar(void);   /* -1 if empty */
int     keyboard_has_data(void);
void    keyboard_inject(char c);  /* inject a char into the buffer */

#endif
