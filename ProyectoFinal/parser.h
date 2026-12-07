#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "lexer.h"

#define MAX_VALOR_OPERANDO 64
#define MAX_MENSAJE_ERROR  160
#define MAX_OPERANDOS_INST 2

typedef enum {
    OPERANDO_REGISTRO,
    OPERANDO_INMEDIATO,
    OPERANDO_MEMORIA,
    OPERANDO_ETIQUETA
} TipoOperando;

typedef enum {
    SENTENCIA_VACIA,
    SENTENCIA_DIRECTIVA,
    SENTENCIA_ETIQUETA,
    SENTENCIA_INSTRUCCION,
    SENTENCIA_ERROR_SINTACTICO
} TipoSentencia;

typedef struct {
    TipoOperando tipo;
    char valor[MAX_VALOR_OPERANDO];
    int tamano;                 // 8, 16 o 32 bits; 0 si es implicito
    int64_t valor_numerico;     // Valor numerico si tipo == OPERANDO_INMEDIATO
    bool tiene_valor_numerico;
} Operando;

typedef struct {
    char mnemonico[MAX_MNEMONICO];
    Operando operandos[MAX_OPERANDOS_INST];
    size_t cantidadOperandos;

    TipoSentencia tipo_sentencia;
    char etiqueta[MAX_ETIQUETA];
    char directiva[MAX_DIRECTIVA];
    char argumento_directiva[MAX_VALOR_OPERANDO];
    size_t numeroLinea;
    size_t columnaError;
    char mensajeError[MAX_MENSAJE_ERROR];
} Instruccion;

/* Modulo 1.
   Retorna true unicamente cuando se reconoce una instruccion completa y sintacticamente valida.
   Para lineas vacias, directivas, etiquetas solas o errores sintacticos retorna false.
 */
bool analizar_instruccion(
    Token *tokens,
    size_t cantidad,
    Instruccion *instruccion
);

int obtener_tamano_registro(const char *registro);
const char *obtener_nombre_tipo_operando(TipoOperando tipo);
const char *obtener_nombre_tipo_sentencia(TipoSentencia tipo);
void imprimir_instruccion(const Instruccion *instruccion);

#endif
