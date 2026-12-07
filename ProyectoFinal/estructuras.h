//DEFINICIÓN DE ESTRUCTURAS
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

// NUEVO: Se cambio valor a un arreglo de 64 caracteres para permitir operandos de memoria mas largos
typedef struct {
    TipoOperando tipo;
    char valor[64];        // Cadena con la representación textual ("EAX", "10", "[EBX]")
    uint8_t tamano_bits;   // Ancho del operando (8, 16 o 32 bits)
} Operando;

// NUEVO: ahora Instruccion indica si hay una etiqueta con un booleano y el tamaño de la misma
typedef struct {
    bool tieneEtiqueta;
    char etiqueta[64];       // Nombre de la etiqueta si existe
    char mnemonico[10];      // Cadena del mnemónico en mayúsculas ("MOV", "ADD", "SUB")
    Operando operandos[2];   // Soporte para hasta 2 operandos (Destino, Fuente)
    uint8_t cantidadOperandos;
    uint32_t numeroLinea;    // Para rastreo y reporte de errores sintácticos
} Instruccion;

// NUEVO: SE AñADIO LA OPCION DE DESPLAZAMIENTO RELATIVO PARA INSTRUCCIONES DE SALTO
typedef struct {
    uint8_t bytes[16];   // Las instrucciones x86 tienen un tamaño máximo de 15 bytes
    uint8_t longitud;   // Número exacto de bytes generados
    bool requiereParcheo;         // true si contiene desplazamiento relativo hacia etiqueta
    uint8_t offsetDesplazamiento; // Indice dentro de bytes[] donde inicia el desplazamiento
    uint8_t tamanoDesplazamiento; // 1 byte (rel8) o 4 bytes (rel32)
} CodigoMaquina;

#endif
