bits 64
default rel
section .text.entry
global _start
extern kernel_main, __bss_start, __bss_end
_start:
    cli
    cld
    lea rsp, [rel boot_stack_top]
    xor ebp, ebp
    mov rdx, rdi
    lea rdi, [rel __bss_start]
    lea rcx, [rel __bss_end]
    sub rcx, rdi
    xor eax, eax
    rep stosb
    mov rdi, rdx
    call kernel_main
.halt:
    cli
    hlt
    jmp .halt

section .bss
align 16
boot_stack: resb 32768
boot_stack_top:
section .note.GNU-stack noalloc noexec nowrite progbits
