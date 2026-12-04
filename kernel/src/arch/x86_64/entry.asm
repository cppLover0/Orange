bits 64

global kernel_entry
extern kmain

kernel_entry:
    mov rsp, stack_top
    xor rbp, rbp
    call kmain
    hlt

section .bss
align 16
stack_bottom:
    resb (128 * 1024)
stack_top: