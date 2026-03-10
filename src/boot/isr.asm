; JokelaOS — ISR and IRQ assembly stubs

section .text

extern isr_handler
extern irq_handler

; Macro for exceptions that do NOT push an error code
%macro ISR_NOERR 1
global isr%1
isr%1:
    push dword 0            ; Dummy error code
    push dword %1           ; Interrupt number
    jmp isr_common
%endmacro

; Macro for exceptions that push an error code
%macro ISR_ERR 1
global isr%1
isr%1:
    push dword %1           ; Interrupt number (error code already on stack)
    jmp isr_common
%endmacro

; Macro for IRQ stubs
%macro IRQ 2
global irq%1
irq%1:
    push dword 0            ; Dummy error code
    push dword %2           ; Remapped interrupt number
    jmp irq_common
%endmacro

; --- CPU Exceptions (0-31) ---
ISR_NOERR 0                ; Division by zero
ISR_NOERR 1                ; Debug
ISR_NOERR 2                ; NMI
ISR_NOERR 3                ; Breakpoint
ISR_NOERR 4                ; Overflow
ISR_NOERR 5                ; Bound range exceeded
ISR_NOERR 6                ; Invalid opcode
ISR_NOERR 7                ; Device not available
ISR_ERR   8                ; Double fault
ISR_NOERR 9                ; Coprocessor segment overrun
ISR_ERR   10               ; Invalid TSS
ISR_ERR   11               ; Segment not present
ISR_ERR   12               ; Stack-segment fault
ISR_ERR   13               ; General protection fault
ISR_ERR   14               ; Page fault
ISR_NOERR 15               ; Reserved
ISR_NOERR 16               ; x87 FPU error
ISR_ERR   17               ; Alignment check
ISR_NOERR 18               ; Machine check
ISR_NOERR 19               ; SIMD floating-point
ISR_NOERR 20               ; Virtualization exception
ISR_ERR   21               ; Control protection
ISR_NOERR 22               ; Reserved
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR   29               ; VMM communication
ISR_ERR   30               ; Security exception
ISR_NOERR 31               ; Reserved

; --- Syscall (int 0x80) ---
ISR_NOERR 128

; --- Hardware IRQs (mapped to IDT 32-47) ---
IRQ 0,  32                 ; PIT timer
IRQ 1,  33                 ; Keyboard
IRQ 2,  34                 ; Cascade
IRQ 3,  35                 ; COM2
IRQ 4,  36                 ; COM1
IRQ 5,  37                 ; LPT2
IRQ 6,  38                 ; Floppy
IRQ 7,  39                 ; LPT1 / spurious
IRQ 8,  40                 ; CMOS RTC
IRQ 9,  41                 ; Free
IRQ 10, 42                 ; Free
IRQ 11, 43                 ; Free (RTL8139 later)
IRQ 12, 44                 ; PS/2 mouse
IRQ 13, 45                 ; FPU
IRQ 14, 46                 ; Primary ATA
IRQ 15, 47                 ; Secondary ATA

; --- Common ISR handler stub ---
isr_common:
    pusha                   ; Push EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI
    mov ax, ds
    push eax                ; Save data segment

    mov ax, 0x10            ; Load kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp                ; Pass pointer to registers_t
    call isr_handler
    add esp, 4

    pop eax                 ; Restore data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8              ; Pop interrupt number and error code
    iret

; --- Common IRQ handler stub ---
irq_common:
    pusha
    mov ax, ds
    push eax

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call irq_handler
    add esp, 4

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8
    iret
