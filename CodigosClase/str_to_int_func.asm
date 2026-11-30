str_to_int:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov edi, [ebp+8]
    mov esi, [ebp+12]
    xor eax, eax
    xor ebx, ebx
    xor ecx, ecx
    mov bl, byte [esi]
    cmp bl, '-'
    jne bucle_conversion
    mov ecx, 1
    inc esi

bucle_conversion:
    mov bl, byte [esi]
    cmp bl, 10
    je fin_cadena
    cmp bl, '0'
    je fin_cadena
    cmp bl, '9'
    ja sin_cadena
    sub bl, '0'
    imul eax, 10
    add eax, ebx
    inc esi
    jmp bucle_conversion

sin_cadena:
    cmp ecx, 1
    je guardar
    neg eax

guardar:
    mov [edi], eax
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret