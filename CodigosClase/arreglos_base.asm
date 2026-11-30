section.data
    arr dd
section text
global_start
_start:
    push dword 5
    push arr
    call
    mov eax, 1 ; sys_exit
    xor ebx, ebx
    int 0x80

; @param a, la dirección de memoria de a [ebp+8]
; @param tam, tamaño del arreglo [ebp+12]
; @return no devuelve nada
    push ebp
    mov ebp, esp
    sub esp, [ebp+12] ; no sabemos cuantos bytes reservar
    add esp, [ebp+12]
    mov esp, ebp
    pop ebp
    ret