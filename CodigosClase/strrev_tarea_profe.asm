; Código de la tarea hecho por la profesora
start:
    mov esi, [ebp+8]
    mov eax, [ebp-12]
    mov ebx, [ebp-16]
    cmp eax, ebx
    jge end
    mov cl, [esi+eax]
    mov ch, [esi+ebx]
    mov [esi+eax], ch
    mov [esi+ebx], cl
    inc dword [ebp-12]
    dec dword [ebp-16]
    jmp start

end: