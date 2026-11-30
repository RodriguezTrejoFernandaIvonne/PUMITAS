; @details función para leer un entero
; @param dir eax
section.bss
    buffer resb 12
section.text
global_start
start:
    call scan_int
    call print_int
    mov eax, 1
    mov ebx, 0
    int 0x80

scan_int:
    push ebp
    mov ebp, esp
    mov eax, 3
    mov ebx, 0
    mov ecx, buffer
    mov edx, 12
    int 0x80
    push buffer
    call str_to_int
    add esp, 4
    mov esp, ebp
    pop ebp
    ret

print_int:
    push ebp
    mov esp, esp
    push buffer
    push eax
    call int_to_str
    add esp, 8
    mov ecx, buffer
    call strlen
    mov edx, eax
    mov eax, 4
    mov ebx, 1
    mov ecx, buffer
    int 0x80
    mov esp, ebp
    pop ebp
    ret