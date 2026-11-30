; Prueba de analizador lexico linea por linea
section .text
global _start

_start:
    MOV EAX, 10               ; Operando decimal
    ADD EBX, 0x20             ; Hexadecimal 0x
    SUB ECX, 0FFh             ; Hexadecimal con sufijo h
    MOV EAX, [EBX+4]          ; Direccionamiento indirecto
    CMP ESI, [EDI-8*2]        ; Varios operadores

ciclo:
    JMP ciclo                 ; Salto a etiqueta
    MOV EDX, @12G4 #          ; Caracteres desconocidos
