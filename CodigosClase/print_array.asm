extern print_int
extern print_str
section.text
global print_array
print_array:
    push ebp
    mov ebp, esp
    push esi
    push ebx
    mov esi, 0
    mov ebx, [ebp+8]

begin_print:
    cmp esi, [ebp+12]
    jge .end_print ; salta si es >=
    mov eax, 4
    mul esi ; el resultado de la mul queda en eax
    mov ecx, [ebp+8]
    add ecx, eax
    mov eax, [ecx] ; el dato que está almacenada en ecx
    push dword [ecx]
    call print_int
    add esp, 4
    push dword 2
    push str1
    call print_str
    add esp, 8 ; porque son 2 dobles palabras
    inc esi
    jmp begin_print

.end_print:
    pop ebx
    pop esi
    call print_ln ; imprime salto de linea
    mov esp, ebp
    pop ebp
    ret

section.data
    str1 db ", "