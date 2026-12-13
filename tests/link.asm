; Needs an external object providing bib_value (see link_integration.cpp).
extern bib_value
section .rodata
own_name: db "link.asm", 0      ; relative: resolves from the source folder
section .text
global _start
_start:
    call bib_value
    mov rbx, rax
    mov eax, 2                  ; open(own_name, O_RDONLY)
    lea rdi, [rel own_name]
    xor esi, esi
    syscall
    mov rdi, rbx
    mov eax, 60
    syscall
