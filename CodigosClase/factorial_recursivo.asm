Factorial:
    push ebp
    mov ebp, esp
    push esi
    mov esi, [ebp+12]
    cmp esi, 0
    je caso_base
    cmp esi, 1
    je caso_base
    ; recursión factorial (n - 1)
    mov eax, esi
    sub eax, 1
    push eax
    call factorial
    add esp, 4
    mov ecx, [ebp+12]
    imul eax, ecx
    mov [ebp+8], eax
    jmp fin_factorial

caso_base:
    mov dword [ebp+8], 1

fin_factorial:
    pop esi
    mov esp, ebp
    pop ebp
    ret