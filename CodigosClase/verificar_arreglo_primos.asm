verificar_arreglo_primos:
    push ebp
    mov ebp, esp
    push ebx
    push esi
    push edi
    mov ebx, [ebp+8]
    mov ecx, [ebp+12]
    mov esi, 0

begin_w_arr:
    cmp esi, ecx
    jge .fin_arr
    mov eax, esi
    shl eax, 2 ; eax = i * 4 (tam de un entero de 32 bits)
    mov edx, [ebx+eax]
    push edx
    call func_primo
    add esp, 4
    cmp eax, 1
    jne no_es_primo

no_es_primo:
    inc esi
    jmp begin_w_arr

.fin_arr:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret