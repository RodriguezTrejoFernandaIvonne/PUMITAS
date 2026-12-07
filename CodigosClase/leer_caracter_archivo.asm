global_start
section data
    msg_error_1 db "error fatal: faltan argumentos", 10, 0
    msg_error_2 db "error: no se pudo abrir el archivo", 0
section.text
_start:
    push ebp
    mov ebp, esp
    sub esp, 6
    mov byte [ebp-6], 0
    cmp dword [ebp+4], 2
    jl .error_1
    mov eax, 5
    mov ebx, [ebp+12]
    mov ecx, 0
    int 0x80
    mov [ebp-4], eax
    test eax, eax
    js .error_apertura

ciclo_lectura:
    mov eax, 3
    mov ebx, [ebp-4]
    mov ecx, [ebp-5]
    mov edx, 1
    int 0x80
    test eax, eax
    js .error_lectura
    jz .fin_ciclo_lectura
    lea ebx, [ebp-5]
    push ebx
    call print_str
    add esp, 4
    jmp ciclo_lectura

.error_lectura:
    jmp .fin_ciclo_lectura

.fin_ciclo_lectura:
    mov eax, 6
    mov ebx, [ebp-4]
    int 0x80
    jmp .salir

.error_apertura:
    push msg_error_2
    call print_str
    add esp, 4
    push [ebp+12]
    call print_str
    add esp, 4
    jmp .salir

.error_1:
    push msg_error_1
    call print_str
    add esp, 4

.salir:
    add esp, 6
    mov esp, ebp
    pop ebp
    ret