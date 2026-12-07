//DEFINICIÓN DE ESTRUCTURAS
#ifndef ESTRUCTURAS_H
#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include <stdint.h>
#include <stdbool.h>

// Clasificación de los tipos de operandos reconocidos por el sistema
typedef enum {
    OPERANDO_NINGUNO,
    OPERANDO_REGISTRO,
    OPERANDO_INMEDIATO,
    OPERANDO_MEMORIA,
    OPERANDO_ETIQUETA
} TipoOperando;

// Estructura que representa un operando individual dentro de una instrucción
typedef struct {
    TipoOperando tipo;
    char valor[32];        // Cadena con la representación textual ("EAX", "10", "[EBX]")
    uint8_t tamano_bits;   // Ancho del operando (8, 16 o 32 bits)
} Operando;

// Estructura sintáctica completa de una instrucción de ensamblador
typedef struct {
    char mnemonico[10];      // Cadena del mnemónico en mayúsculas ("MOV", "ADD", "SUB")
    Operando operandos[2];   // Soporte para hasta 2 operandos (Destino, Fuente)
    uint8_t cantidadOperandos;
    uint32_t numeroLinea;    // Para rastreo y reporte de errores sintácticos
} Instruccion;

// Estructura del código máquina resultante codificado para IA-32
typedef struct {
    uint8_t bytes[16];   // Las instrucciones x86 tienen un tamaño máximo de 15 bytes
    uint8_t longitud;   // Número exacto de bytes generados
} CodigoMaquina;

#endif
