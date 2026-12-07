# Ensamblador IA-32 
## Etapa 4 (Análisis Sintáctico y Codificación)

Implementación modular en **C (C11)** del ensamblador IA-32, integrando las etapas previas (`lector` y `lexer`) con los dos nuevos módulos requeridos en la Etapa 4: **Análisis Sintáctico (`parser`)** y **Codificación de Instrucciones (`codificador`)**.

## Arquitectura de Módulos

Cada etapa mantiene una separación estricta de responsabilidades:

1. **Lector de archivo fuente (`lector.h`, `lector.c`)**
   - Abre, lee línea por línea y cierra el archivo `.asm` preservando el número de línea.
2. **Analizador léxico (`lexer.h`, `lexer.c`)**
   - Convierte cada línea en tokens tipificados (`TOKEN_MNEMONICO`, `TOKEN_REGISTRO`, `TOKEN_NUMERO`, `TOKEN_COMA`, `TOKEN_CORCHETE_ABRE`, `TOKEN_CORCHETE_CIERRA`, `TOKEN_OPERADOR`, `TOKEN_DIRECTIVA`, `TOKEN_IDENTIFICADOR`, `TOKEN_COMENTARIO`, `TOKEN_FIN_LINEA`, `TOKEN_DESCONOCIDO`).
3. **Módulo 1 — Análisis sintáctico (`parser.h`, `parser.c`)**
   - Recibe los tokens de una línea (`analizar_instruccion`).
   - Distingue líneas vacías/comentarios, directivas (`BITS 32`, `SECTION`, `GLOBAL`, etc.), etiquetas (`_start:`) e instrucciones completas.
   - Clasifica cada operando en `OPERANDO_REGISTRO`, `OPERANDO_INMEDIATO`, `OPERANDO_MEMORIA` o `OPERANDO_ETIQUETA`, registrando su valor normalizado, valor numérico (decimal, `0x...`, `...h`, con o sin signo) y tamaño en bits (`8`, `16`, `32` o implícito).
   - Valida errores sintácticos: operandos faltantes, exceso de operandos, separadores `,` faltantes o sobrantes, expresiones de memoria mal formadas (`[EBX+4`, `[]`, `[EBX+]`) y tokens desconocidos.
4. **Módulo 2 — Codificación IA-32 (`codificador.h`, `codificador.c`)**
   - Recibe la estructura `Instruccion` ya validada por el parser (`codificar_instruccion`).
   - Clasifica la forma de operación (`clasificar_forma_operacion`).
   - Obtiene dinámicamente el código numérico de los 8 registros de 32 bits (`EAX=0`, `ECX=1`, `EDX=2`, `EBX=3`, `ESP=4`, `EBP=5`, `ESI=6`, `EDI=7`).
   - Calcula dinámicamente el byte **ModR/M** (`calcular_modrm(mod, reg, rm)`).
   - Serializa inmediatos de 32 bits en formato **little-endian**.
   - Reporta con mensajes claros las instrucciones o combinaciones de operandos que aún no están soportadas en la Etapa 4 (memoria, etiquetas, registros de 8/16 bits, `CMP`, `JMP`, `ADD/SUB reg, imm`).

## Formas de Operación Soportadas (32 bits)

Forma de operación:
- `MOV reg32, imm32`
- `MOV reg32, reg32`
- `ADD reg32, reg32`
- `SUB reg32, reg32`

## Compilación

### Linux / macOS / WSL
```bash
gcc -Wall -Wextra -Wpedantic -std=c11 -o ensamblador main.c lector.c lexer.c parser.c codificador.c
```
O mediante `make`:
```bash
make
```

### Windows (MinGW / GCC)
```powershell
gcc -Wall -Wextra -Wpedantic -std=c11 -o ensamblador.exe main.c lector.c lexer.c parser.c codificador.c
```

## Ejecución y Pruebas

```bash
# Prueba oficial de la Etapa 4
./ensamblador prueba_etapa4.asm

# Solo salida hexadecimal pura
./ensamblador prueba_etapa4.asm --hex

# Incluyendo el detalle completo de tokens del lexer
./ensamblador prueba_etapa4.asm --tokens

# Pruebas ampliadas (todos los registros de 32 bits, hex y negativos)
./ensamblador prueba_completa.asm

# Pruebas de errores sintácticos y combinaciones no soportadas
./ensamblador prueba_errores.asm

# Archivo de prueba original del equipo
./ensamblador ejemplo.asm
```

### Salida esperada para prueba_etapa4.asm --hex
```text
B8 0A 00 00 00
BB 14 00 00 00
01 D8
29 D8
```
