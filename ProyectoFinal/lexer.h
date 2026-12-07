#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>
#include "lector.h"

#define MAX_TOKENS_POR_LINEA 15
#define MAX_ENTRADAS_DICCIONARIO 60

typedef enum {
    TOKEN_MNEMONICO,
    TOKEN_REGISTRO,
    TOKEN_IDENTIFICADOR,
    TOKEN_NUMERO,
    TOKEN_COMA,
    TOKEN_CORCHETE_ABRE,
    TOKEN_CORCHETE_CIERRA,
    TOKEN_OPERADOR,
    TOKEN_DIRECTIVA,
    TOKEN_COMENTARIO,
    TOKEN_FIN_LINEA,
    TOKEN_DESCONOCIDO
    TOKEN_SEPARADOR
    TOKEN_PALABRA_RESERVADA
    TOKEN_INSTRUCCION
} TipoToken;

typedef struct {
    TipoToken tipo;
    char *lexema;
    size_t numeroLinea;
    size_t columna;
    int retorno_linea;
} Token;

typedef struct {
    Token tokens[MAX_TOKENS_POR_LINEA];
    size_t cantidad;
    int estado_linea;
} TokensLinea;

typedef struct {
    char clave[20];
    TipoToken tipo;
} EntradaDiccionario;

typedef struct {
    EntradaDiccionario entradas[MAX_ENTRADAS_DICCIONARIO];
    size_t total;
} DiccionarioC;

void inicializar_diccionario(DiccionarioC *dic);
int buscar_en_diccionario(const DiccionarioC *dic, const char *palabra, TipoToken *tipo_encontrado);

int analizar_linea(const LineaFuente *linea, const DiccionarioC *dic, TokensLinea *resultado);
const char *obtener_nombre_tipo_token(TipoToken tipo);
const char *describir_paso_flujo(const TokensLinea *resultado, size_t indice);
void imprimir_tokens_linea(const TokensLinea *resultado);
void liberar_tokens_linea(TokensLinea *resultado);

#endif
