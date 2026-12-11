bits 64
default rel

section .text
extern irq_dispatch, irq_stack
global arch_gdt_load
arch_gdt_load:
    lgdt [rdi]
    push 8
    lea rax, [rel .loaded]
    push rax
    retfq
.loaded:
    mov eax, 16
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov eax, 40
    ltr ax
    ret

%macro ISR 1
isr%+%1:
%if %1 != 8 && %1 != 10 && %1 != 11 && %1 != 12 && %1 != 13 && %1 != 14 && %1 != 17 && %1 != 21 && %1 != 29 && %1 != 30
    push 0
%endif
    push %1
    jmp irq_entry
%endmacro
%assign i 0
%rep 256
ISR i
%assign i i+1
%endrep

irq_entry:
    cld
    push rax
    push rbx
    push rcx
    push rdx
    push rbp
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    mov r12, rsp
    and rsp, -16
    call irq_stack
    mov rsp, rax
    mov rdi, r12
    call irq_dispatch
    mov rsp, rax
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rbp
    pop rdx
    pop rcx
    pop rbx
    pop rax
    add rsp, 16
    iretq

section .rodata
global isr_table
isr_table:
%assign i 0
%rep 256
    dq isr%+i
%assign i i+1
%endrep

section .note.GNU-stack noalloc noexec nowrite progbits
