; JokelaOS — Multiboot v1 entry point

section .multiboot
align 4
    dd 0x1BADB002                           ; Multiboot magic
    dd 0x00000003                           ; Flags: page-align modules + memory map
    dd -(0x1BADB002 + 0x00000003)           ; Checksum

section .bss
align 16
stack_bottom:
    resb 16384              ; 16 KB kernel stack
stack_top:

section .text
global _start
global stack_top
extern kmain

_start:
    mov esp, stack_top
    push 0
    popf                    ; Clear EFLAGS

    push ebx                ; Multiboot info struct pointer
    push eax                ; Multiboot magic number
    call kmain

    cli
.hang:
    hlt
    jmp .hang
