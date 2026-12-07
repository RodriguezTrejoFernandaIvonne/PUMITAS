; @brief: función que determina si un número es primo
func_primo:
    push ebp
    mov ebp, esp
    push esi
    sub esp, 4
    add esp, 4
    cmp dword [ebp+12], 1
    jle no_primo
    mov esi, 2

begin_w1:
    mov eax, esi
    cmp eax, [ebp+12]
    setl al
    movzx eax, al
    mov [ebp-8], eax
    cmp dword [ebp-8], 0
    je primo_verdadero
    mov eax, [ebp+12]
    cdq ; extensión de signo para la división
    idiv esi
    cmp edx, 0
    jne incrementar
    jmp no_primo

incrementar:
    inc esi
    jmp .begin_w1

primo_verdadero:
    mov [ebp+8], dword 1
    jmp .fin

no_primo:
    mov [ebp+8], dword 0
    jmp .fin

.fin:
    pop esi
    mov esp, ebp
    pop ebp
    ret