; strrev
strrev:
    push ebp
    mov ebp, esp
    push esi
    sub esp, 16 ; reserva 16 bytes para vars. locales
    mov esi, [ebp+8]
    mov al, [esi] ; leed carácter en str [left] end registro AL
    mov byte [ebp-20], al ; tmp AL
    mov ecx, [ebp+8]
    add ecx, [ebp-16] ; dirección de str [righ]
    push dword [ebp+8] ; argumento de la fun. antes de la llamada
    call str_len
    add esp, 4 ; limpia argumento 'str' de la pila
    mov [ebp-8], eax
    mov dword [ebp-12], 0
    mov eax, [ebp-8] ; eax=len
    dec eax
    mov [ebp-16], eax ; right = eax

start:
    mov eax, [ebp-12]
    mov ebx, [ebp-16]
    cmp eax, ebx
    jge end
    mov dl, [ecx] ; leed carácter en str [right] en dl
    mov [esi], dl ; str [left] = str [right]
    mov al, [ebp-20] ; carga od caracter guardado en tmp
    mov [ecx], al ; str [right] = tmp
    inc dword [ebp-12] ; left += 1
    dec dword [ebp-16] ; right -= 1
    jmp start

end:
    add esp, 16 ; se libera la memoria de vars. locales
    pop esi
    mov esp, ebp
    pop ebp
    ret