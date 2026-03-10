; JokelaOS — context switch
;
; void context_switch(uint32_t *old_esp, uint32_t new_esp)
;
; Saves callee-saved registers on the current stack, stores ESP
; into *old_esp, loads new_esp into ESP, restores callee-saved
; registers from the new stack, and returns.

section .text
global context_switch

context_switch:
    mov eax, [esp + 4]      ; old_esp pointer
    mov ecx, [esp + 8]      ; new_esp value

    ; Save callee-saved registers
    push ebp
    push ebx
    push esi
    push edi

    ; Save current stack pointer
    mov [eax], esp

    ; Switch to new stack
    mov esp, ecx

    ; Restore callee-saved registers from new stack
    pop edi
    pop esi
    pop ebx
    pop ebp
    ret
