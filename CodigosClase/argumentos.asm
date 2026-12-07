global_start
section data
    nl db "\n"
    msg db "falta...", 0
section.text
start:
    push ebp
    mov ebp, esp
    sub esp, 4
    mov eax, [ebp+4] ; eax = argc
    cmp eax, 2
    jge mostrar_args
    push msg
    call print_str
    add esp, 4
    mov eax, 1
    mov ebx, -1
    int 0x80

mostrar_args:
    mov dword [ebp-4], 0
.b_w:
    cmp eax, [ebp-4]
    jge .e_w
    mov ebx, [ebp-4]
    lea ecx, [ebp+ebx*4+4] ; quiero la dirección de memoria
    push eax
    push ecx
    call print_str
    add esp, 4
    push nl
    call print_str
    add esp, 4
    inc dword [ebp-4]
    jmp .b_w

.e_w:
    mov eax, 1
    xor ebx, ebx
    int 0x80