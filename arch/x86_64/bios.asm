; El Torito no-emulation entry. Loads the kernel below 640 KiB in batches,
; then copies it to 1 MiB and enables long mode.
bits 16
org 0x7c00
    jmp 0:start
start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7000
    sti
    mov [drive], dl
    mov di, 0x5010
    xor ebx, ebx
    xor bp, bp
.e820:
    mov eax, 0xe820
    mov edx, 0x534d4150
    mov ecx, 24
    mov dword [es:di+20], 1
    int 0x15
    jc .memory_done
    cmp eax, 0x534d4150
    jne .memory_done
    add di, 24
    inc bp
    cmp bp, 96
    jae .memory_done
    test ebx, ebx
    jnz .e820
.memory_done:
    mov [0x5000], bp
    mov bp, LOAD_SECTORS
.read:
    mov si, dap
    mov dl, [drive]
    mov ah, 0x42
    int 0x13
    jc .error
    add word [dap+6], 128
    inc dword [dap+8]
    dec bp
    jnz .read
    cli
    in al, 0x92
    or al, 2
    and al, 0xfe
    out 0x92, al
    lgdt [gdtr]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:protected
.error:
    mov ax, 0x0e45
    int 0x10
    cli
    hlt
    jmp .error

align 8
gdt: dq 0, 0x00cf9a000000ffff, 0x00cf92000000ffff, 0x00af9a000000ffff
gdtr: dw gdtr-gdt-1
      dd gdt
drive: db 0
align 4
dap: db 16, 0
     dw 1, 0, 0x2000
     dq LOAD_LBA

bits 32
protected:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    cld
    mov esi, 0x20000
    mov edi, 0x100000
    mov ecx, LOAD_SECTORS * 512
    rep movsd
    xor eax, eax
    mov edi, 0x10000
    mov ecx, 7*4096/4
    rep stosd
    mov dword [0x10000], 0x11003
    mov dword [0x10ff8], 0x11003
    mov dword [0x11ff0], 0x12003
    mov edi, 0x11000
    mov eax, 0x12003
    mov ecx, 4
.tables:
    stosd
    add edi, 4
    add eax, 4096
    loop .tables
    mov edi, 0x12000
    mov eax, 0x83
    mov ecx, 2048
.pages:
    stosd
    add edi, 4
    add eax, 0x200000
    loop .pages
    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax
    mov eax, 0x10000
    mov cr3, eax
    mov ecx, 0xc0000080
    rdmsr
    or eax, 1 << 8
    wrmsr
    mov eax, cr0
    or eax, (1 << 31) | (1 << 16)
    mov cr0, eax
    jmp 0x18:long_mode

bits 64
long_mode:
    mov esp, 0x7000
    mov edi, 0x44534249
    mov rax, 0xffffffff80100000
    jmp rax
times 2048-($-$$) db 0
