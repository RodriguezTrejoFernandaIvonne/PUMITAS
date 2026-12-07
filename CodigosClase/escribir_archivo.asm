global_start
section.data
    msg_error_1 db "error, faltan argumentos", 10, 0
    msg_error_2 db "error no se pudo abrir el archivo", 0
    nombre db "Ivonne", 0
section.text
start:
    push ebp
    mov ebp, esp
    sub esp, 8
    cmp dword [ebp+4], 2
    jl .error_1
    mov eax, 5
    mov ebx, [ebp+12]
    mov ecx, 577
    mov edx, 0644 ; permisos de archivos
    int 0x80
    mov [ebp-4], eax
    test eax, eax
    js .error_apertura
    mov ecx, 0

ciclo_escritura:
    cmp ecx, 8
    jge .fin_ciclo
    mov edx, byte [nombre+ecx]
    mov [ebp-5], dl
    mov eax, 4
    mov ebx, [ebp-4]
    lea ecx, [ebp-5]
    mov edx, 1
    int 0x80
    test eax, eax
    js .error_lectura
    inc ecx
    jmp ciclo_escritura

.fin_ciclo:
    mov eax, 6
    mov ebx, [ebp-4]
    int 0x80
    jmp .salir

.error_apertura:
    push msg_error_2
    call print_str
    add esp, 4
    jmp .salir

.error_lectura:
    jmp .fin_ciclo

.error_1:
    push msg_error_1
    call print_str
    add esp, 4

.salir:
    mov eax, 1
    xor ebx, ebx
    int 0x80