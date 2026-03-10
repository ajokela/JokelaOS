#include "keyboard.h"
#include "io.h"
#include "idt.h"

/* Circular input buffer */
static char    kb_buf[KB_BUF_SIZE];
static volatile uint32_t kb_head;   /* next write position */
static volatile uint32_t kb_tail;   /* next read  position */

/* US QWERTY scan-code set 1 → ASCII (lowercase, no modifier) */
static const char scancode_ascii[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/',0,
    '*', 0, ' ',
};

/* Shifted variants */
static const char scancode_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+', '\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,  'A','S','D','F','G','H','J','K','L',':','"','~',
    0,  '|','Z','X','C','V','B','N','M','<','>','?',0,
    '*', 0, ' ',
};

static int shift_held;

static void kb_buf_put(char c) {
    uint32_t next = (kb_head + 1) % KB_BUF_SIZE;
    if (next == kb_tail)
        return;     /* buffer full — drop */
    kb_buf[kb_head] = c;
    kb_head = next;
}

static void keyboard_handler(void) {
    uint8_t sc = inb(0x60);

    /* Track shift state */
    if (sc == 0x2A || sc == 0x36) {         /* L-Shift / R-Shift press */
        shift_held = 1;
        return;
    }
    if (sc == 0xAA || sc == 0xB6) {         /* L-Shift / R-Shift release */
        shift_held = 0;
        return;
    }

    /* Ignore key releases (bit 7 set) */
    if (sc & 0x80)
        return;

    if (sc >= 128)
        return;

    char c = shift_held ? scancode_shift[sc] : scancode_ascii[sc];
    if (c == 0)
        return;

    kb_buf_put(c);
}

int keyboard_getchar(void) {
    if (kb_head == kb_tail)
        return -1;
    char c = kb_buf[kb_tail];
    kb_tail = (kb_tail + 1) % KB_BUF_SIZE;
    return (unsigned char)c;
}

int keyboard_has_data(void) {
    return kb_head != kb_tail;
}

void keyboard_inject(char c) {
    kb_buf_put(c);
}

void keyboard_init(void) {
    kb_head = 0;
    kb_tail = 0;
    shift_held = 0;

    /* Flush any pending scancodes */
    while (inb(0x64) & 1)
        inb(0x60);

    irq_register(1, keyboard_handler);
    irq_unmask(1);
}
