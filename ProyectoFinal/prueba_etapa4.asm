BITS 32
MOV EAX, 10
MOV EBX, 20
ADD EAX, EBX
SUB EAX, EBX
MOV ECX, EDX

; Casos de error sintactico y codificacion
MOV EAX EBX
ADD EAX, EBX 99
MOV EAX, [EBX+4]
