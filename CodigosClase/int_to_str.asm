; @param num eax
; @param str [ebp+8]
int_to_str:
    push ebp
    mov ebp, esp
    push esi
    sub esp, 4
    mov esi, [ebp+8]
    mov dword [ebp-8], 0
    cmp eax, 0
    jge .l1
    mov byte [esi], '-'
    inc dword [ebp-8]
    neg eax
    jmp .l2

.l1:
    cmp eax, 0
    jne .l2
    mov ebx, [ebp-8]
    mov byte [esi+ebx], '0'
    inc dword [ebp-8]
    jmp .l3

.l2:
    cmp eax, 0
    jle .l3
    xor edx, edx
    mov ecx, 10
    div ecx
    add dl, '0'
    mov ebx, [ebp-8]
    mov byte [esi+ebx], dl
    inc dword [ebp-8]
    jmp .l2

.l3:
    mov ebx, [ebp-8]
    mov byte [esi+ebx], '\0'
    push dword [ebp+8]
    call str_rev
    add esp, 4
    pop esi
    mov esp, ebp
    pop ebp
    ret