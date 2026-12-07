nombre db "archivo.txt"
    mov eax, 5
    mov ebx, nombre
    mov ecx, 0 ; solo para la lectura
    int 0x80
    test eax, eax
    js error_apertura
    mov esi, eax ; muevo el descriptor al esi