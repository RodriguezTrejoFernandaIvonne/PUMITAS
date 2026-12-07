BITS 32
section .text
global _start

_start:
    MOV EAX, 10               ; B8 0A 00 00 00
    MOV ECX, 0x12345678       ; B9 78 56 34 12
    MOV EDX, 0FFh             ; BA FF 00 00 00
    MOV EBX, -1               ; BB FF FF FF FF
    MOV ESI, 256              ; BE 00 01 00 00
    MOV EDI, EAX              ; 89 C7
    MOV EAX, EBX              ; 89 D8
    ADD ECX, EDX              ; 01 D1
    SUB ESP, EBP              ; 29 EC
    mov eax, ebx              ; Prueba en minusculas 89 D8
