#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>
#include "lexer.h"
#include "estructuras.h"

// Analiza un arreglo de tokens de una línea y construye la estructura Instruccion.
// Retorna true si la sintaxis es correcta; false si detecta errores.
bool parser_analizar_linea(const Token *tokens, int num_tokens, uint32_t num_linea, Instruccion *out_instruccion);

#endif
