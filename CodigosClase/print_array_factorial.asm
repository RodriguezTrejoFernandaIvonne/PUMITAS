print_array:
    mov esi, 0
    mov ebx, [ebp+8] ; ebx = &a
.loop_print:
    mov eax, [ebx+esi]
    call print_int
    inc esi
    jmp .loop_print

int_factorial:
    push ebp
    mov ebp, esp
    push esi
    cmp dword [ebp+12], 1
    jg .l1 ; si es mayor salta a l1
    mov dword [ebp+8], 1 ; retorna 1
    jmp .end
    mov eax, 1
    cmp esi, 0
    je .end