global_start
section.data
    msg_args db "Faltan argumentos", 0xa, 0
    msg_exito db "El archivo se abrio correctamente.", 0xa, 0
    msg_error db "Error: No se pudo abrir el archivo.", 0xa, 0

section.text
start:
    push ebp
    mov ebp, esp
    sub esp, 4 ; Reservamos 4 bytes en [ebp-4] para guardar el descriptor (fd)
    mov eax, [ebp+4] ; eax argc
    cmp eax, 2
    jge .abrir_archivo
    push msg_args
    call print_str
    add esp, 4
    mov esp, ebp
    pop ebp
    mov eax, 1 ; syscall: sys_exit
    mov ebx, -1
    int 0x80

.abrir_archivo:
    mov eax, 5 ; syscall 5: sys_open
    mov ebx, [ebp+12] ; ebx = argv[1] (puntero al nombre del archivo)
    mov ecx, 0 ; O_RDONLY (0 abrir en modo solo lectura)
    mov edx, 0
    int 0x80
    cmp eax, 0
    jl .error_apertura
    mov [ebp-4], eax
    push msg_exito
    call print_str
    add esp, 4
    ; Cerrar el archivo
    mov eax, 6
    mov ebx, [ebp-4]
    int 0x80
    mov esp, ebp
    pop ebp
    mov eax, 1
    xor ebx, ebx
    int 0x80

.error_apertura:
    push msg_error
    call print_str
    add esp, 4
    mov esp, ebp
    pop ebp
    mov eax, 1
    mov ebx, -1
    int 0x80