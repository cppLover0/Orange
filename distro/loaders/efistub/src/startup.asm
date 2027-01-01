
DEFAULT REL

global start_kernel

; 2 mb of this section will be mapped

section .text align=0x200000

small_stack:
    resb 4096
top_small_stack:

; start_kernel(entry_point, new_cr3)
start_kernel:
    cli

    mov rsp, top_small_stack

    mov rbp, rsi
    mov r15, rdi
    mov r14, rdx

    mov rdi, .end

    push qword 0x08
    mov rax, .compat_mode
    push rax

    retfq

[bits 32]
.compat_mode:

    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss,ax

    mov eax, cr0
    and eax, 0x7FFFFFFF
    mov cr0, eax
    
    mov ecx, 0xC0000080
    rdmsr
    and eax, ~(1 << 8)
    wrmsr

    mov eax, cr4
    and eax, ~((1 << 5) | (1 << 12))
    mov cr4, eax

    mov eax, 7
    mov ecx, 0
    cpuid

    test ecx, (1 << 16)
    jz .4level

.5level:
    mov eax, cr4
    or eax, (1 << 5) | (1 << 12)
    mov cr4, eax
    jmp short .setup_paging
.4level:
    mov eax, cr4
    or eax, (1 << 5)
    and eax, ~(1 << 12)
    mov cr4, eax
    jmp short .setup_paging
.setup_paging:
    mov eax, ebp
    mov cr3, eax

    mov ecx, 0xC0000080
    rdmsr
    or eax, (1 << 8)
    wrmsr

    mov eax, cr0
    or eax, (1 << 31)       
    mov cr0, eax

    mov eax, edi

    push dword 0x18
    push eax

    retf

[bits 64]
.end:
    mov ax, 0
    mov ds, ax
    mov es, ax
    mov ss, ax
    xor ax, ax
    mov fs, ax
    mov gs, ax

    mov rax, r15
    mov rdi, r14
    jmp rax