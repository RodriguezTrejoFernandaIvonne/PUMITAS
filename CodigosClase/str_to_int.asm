section data
    num dd 0
    i dd 0
    signo dd 1
    msg db "Ingrese un número", 10
    len equ $-msg
section.bss
    numstr resb 12
section text
global_start
strtomt:
    eax, 4
    Mov ebx, 1
    MOV ecx, msg
    mov edx, len
    int 0x80
    mov byte [signo]
    mov byte [ ]
    mov dword [num], 0
    mov ebx, numstr
    mov esi, []
    cmp [ebx+esi], '\n'
    je fin
    mov al, [ebx+esi]
    sub al, '0'