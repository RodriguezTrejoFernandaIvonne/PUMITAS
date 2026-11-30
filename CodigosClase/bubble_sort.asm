; prologo
push edi
push esi
push ebx
mov esi, 0
mov edx, [ebp+12]
dec edx
mov ebx, [ebp+8] ; ebx=&a
cmp esi, edx
jge end_w1
mov edi, 0
mov ecx, edx
sub edx, esi
mov ebx, [ebp+8] ; ebx=&a dir. arreglo
cmp edi, ecx
jge end_w2
mov eax, 4
mul edi
mov edx, [ebx+eax]
push ecx
add eax, 4
mov ecx, [ebx+eax]
push ecx
pop ecx
pop edx
cmp edx, ecx
jle end_cmp
push edx
mov eax, edi
mov edx, 4
mul edx
mov [ebx+eax], ecx
add eax, 4
pop edx
mov [ebx+eax], edx

end_cmp:
    inc edi
    mov edx, [ebp+12]
    dec edx
    sub edx, esi
    jmp begin_w2

end_w2:
    inc esi
    jmp begin_w1

end_w1:
    pop edi
    pop esi
    pop ebx
    mov esp, ebp
    pop ebp
    ret