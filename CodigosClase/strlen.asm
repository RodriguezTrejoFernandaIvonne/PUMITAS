global str_len
section data
section text

strlen:
    push ebp
    mov ebp, esp
    push esi
    sub esp, 4 ; int len; int lenoreserve memoria
    mov dword [ebp-8], 0 ; len 0
    mov esi, [ebp+8] ; esi = &str

.start:
    add esi, ecx ; len esi
    cmp byte [esi], '1'
    je .end
    inc dword [ebp-8] ; solo incrementa la cantidad de memoria
    jmp .start

.end:
    mov eax, [ebp-8]
    add esp, 4
    pop esi ; guarda lo que está en la cima de la pila del esi anterior
    mov esp, ebp
    pop ebp
    ret