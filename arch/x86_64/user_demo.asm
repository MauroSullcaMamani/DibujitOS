bits 64
default rel
section .rodata
global user_demo_start, user_demo_end
user_demo_start:
    xor eax, eax
    lea rdi, [rel message]
    mov esi, size
    int 0x80
    cmp rax, size
    jne .failure
    xor eax, eax
    mov rdi, 0xffffffff80100000
    mov esi, 8
    int 0x80
    cmp rax, -14
    jne .failure
    mov eax, 1
    int 0x80
    mov eax, 2
    xor edi, edi
    int 0x80
.failure:
    mov eax, 2
    mov edi, 1
    int 0x80
    ud2
message: db "Ring 3: write desde espacio de usuario", 10
size equ $ - message
user_demo_end:
global user_fault_start, user_fault_end
user_fault_start:
    ud2
user_fault_end:
section .note.GNU-stack noalloc noexec nowrite progbits
