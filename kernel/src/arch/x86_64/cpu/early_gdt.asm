
[bits 64]

global early_gdt_reload_segments

early_gdt_reload_segments:
    push qword 0x08
    mov rax, .reload
    push rax
    retfq
.reload:
    mov ax, 0
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    ret