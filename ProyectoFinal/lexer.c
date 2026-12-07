#include "lexer.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int comparar_sin_mayus(const char *a, const char *b) {
    while (*a && *b) {
        int diff = toupper((unsigned char)*a) - toupper((unsigned char)*b);
        if (diff != 0) return diff;
        a++;
        b++;
    }
    return toupper((unsigned char)*a) - toupper((unsigned char)*b);
}

static char *crear_lexema(const char *inicio, size_t longitud) {
    char *copia = (char *)malloc(longitud + 1);
    if (copia != NULL) {
        memcpy(copia, inicio, longitud);
        copia[longitud] = '\0';
    }
    return copia;
}

static void agregar_entrada_dic(DiccionarioC *dic, const char *clave, TipoToken tipo) {
    if (dic->total >= MAX_ENTRADAS_DICCIONARIO) return;
    strncpy(dic->entradas[dic->total].clave, clave, sizeof(dic->entradas[dic->total].clave) - 1);
    dic->entradas[dic->total].clave[sizeof(dic->entradas[dic->total].clave) - 1] = '\0';
    dic->entradas[dic->total].tipo = tipo;
    dic->total++;
}

void inicializar_diccionario(DiccionarioC *dic) {
    if (dic == NULL) return;
    dic->total = 0;

    const char *mnemonicos[] = {
        "MOV", "ADD", "SUB", "CMP",
        "JMP", "JE", "JNE", "JG", "JL", "JGE", "JLE", "JZ", "JNZ"
    };
    size_t num_mnem = sizeof(mnemonicos) / sizeof(mnemonicos[0]);
    for (size_t i = 0; i < num_mnem; i++) {
        agregar_entrada_dic(dic, mnemonicos[i], TOKEN_MNEMONICO);
    }

    const char *registros[] = {
        "EAX", "EBX", "ECX", "EDX", "ESI", "EDI", "ESP", "EBP",
        "AX",  "BX",  "CX",  "DX",  "SI",  "DI",  "SP",  "BP",
        "AL",  "AH",  "BL",  "BH",  "CL",  "CH",  "DL",  "DH"
    };
    for (size_t i = 0; i < 24; i++) {
        agregar_entrada_dic(dic, registros[i], TOKEN_REGISTRO);
    }

    const char *directivas[] = {
        "BITS", "SECTION", "GLOBAL", "EXTERN", "DB", "DW", "DD", ".DATA", ".TEXT", ".BSS"
    };
    for (size_t i = 0; i < 10; i++) {
        agregar_entrada_dic(dic, directivas[i], TOKEN_DIRECTIVA);
    }
}

int buscar_en_diccionario(const DiccionarioC *dic, const char *palabra, TipoToken *tipo_encontrado) {
    if (dic == NULL || palabra == NULL) return 0;
    for (size_t i = 0; i < dic->total; i++) {
        if (comparar_sin_mayus(dic->entradas[i].clave, palabra) == 0) {
            if (tipo_encontrado != NULL) {
                *tipo_encontrado = dic->entradas[i].tipo;
            }
            return 1;
        }
    }
    return 0;
}

static int es_numero_valido(const char *lexema) {
    size_t len = strlen(lexema);
    if (len == 0) return 0;
    char *fin_ptr = NULL;

    if (len > 2 && lexema[0] == '0' && (lexema[1] == 'x' || lexema[1] == 'X')) {
        strtol(lexema, &fin_ptr, 16);
        return (*fin_ptr == '\0');
    }

    if (len > 1 && (lexema[len - 1] == 'h' || lexema[len - 1] == 'H') &&
        isdigit((unsigned char)lexema[0])) {
        char temporal[64];
        if (len - 1 >= sizeof(temporal)) return 0;
        memcpy(temporal, lexema, len - 1);
        temporal[len - 1] = '\0';
        strtol(temporal, &fin_ptr, 16);
        return (*fin_ptr == '\0');
    }

    strtol(lexema, &fin_ptr, 10);
    return (*fin_ptr == '\0');
}

static int guardar_token(TokensLinea *resultado, TipoToken tipo, const char *inicio,
                         size_t longitud, size_t linea, size_t columna, int retorno_linea) {
    if (resultado->cantidad >= MAX_TOKENS_POR_LINEA) {
        return 0;
    }

    char *lexema = crear_lexema(inicio, longitud);
    if (lexema == NULL) return 0;

    resultado->tokens[resultado->cantidad].tipo = tipo;
    resultado->tokens[resultado->cantidad].lexema = lexema;
    resultado->tokens[resultado->cantidad].numeroLinea = linea;
    resultado->tokens[resultado->cantidad].columna = columna;
    resultado->tokens[resultado->cantidad].retorno_linea = retorno_linea;
    resultado->cantidad++;
    return 1;
}

int analizar_linea(const LineaFuente *linea, const DiccionarioC *dic, TokensLinea *resultado) {
    if (linea == NULL || resultado == NULL) return 0;

    resultado->cantidad = 0;
    resultado->estado_linea = 1;

    const char *texto = linea->contenido;
    size_t i = 0;
    size_t n = strlen(texto);

    while (i < n) {
        if (isspace((unsigned char)texto[i])) {
            i++;
            continue;
        }

        if (resultado->cantidad >= MAX_TOKENS_POR_LINEA - 1) {
            resultado->estado_linea = -1;
            break;
        }

        size_t col = i + 1;

        if (texto[i] == ';') {
            guardar_token(resultado, TOKEN_COMENTARIO, &texto[i], n - i,
                          linea->numeroLinea, col, resultado->estado_linea);
            break;
        }

        if (texto[i] == ',') {
            guardar_token(resultado, TOKEN_COMA, &texto[i], 1, linea->numeroLinea, col, resultado->estado_linea);
            i++;
            continue;
        }
        if (texto[i] == '[') {
            guardar_token(resultado, TOKEN_CORCHETE_ABRE, &texto[i], 1, linea->numeroLinea, col, resultado->estado_linea);
            i++;
            continue;
        }
        if (texto[i] == ']') {
            guardar_token(resultado, TOKEN_CORCHETE_CIERRA, &texto[i], 1, linea->numeroLinea, col, resultado->estado_linea);
            i++;
            continue;
        }

        if (strchr("+-*/", texto[i]) != NULL) {
            guardar_token(resultado, TOKEN_OPERADOR, &texto[i], 1, linea->numeroLinea, col, resultado->estado_linea);
            i++;
            continue;
        }

        if (isdigit((unsigned char)texto[i])) {
            size_t inicio = i;
            while (i < n && isalnum((unsigned char)texto[i])) {
                i++;
            }
            size_t longitud = i - inicio;
            char *temporal = crear_lexema(&texto[inicio], longitud);
            if (temporal == NULL) return 0;

            TipoToken tipo = es_numero_valido(temporal) ? TOKEN_NUMERO : TOKEN_DESCONOCIDO;
            free(temporal);

            guardar_token(resultado, tipo, &texto[inicio], longitud, linea->numeroLinea, col, resultado->estado_linea);
            continue;
        }

        if (isalpha((unsigned char)texto[i]) || texto[i] == '_' || texto[i] == '.') {
            size_t inicio = i;
            while (i < n && (isalnum((unsigned char)texto[i]) || texto[i] == '_' || texto[i] == '.')) {
                i++;
            }
            int es_etiqueta = 0;
            if (i < n && texto[i] == ':') {
                es_etiqueta = 1;
                i++;
            }

            size_t longitud = i - inicio;
            char *palabra = crear_lexema(&texto[inicio], longitud);
            if (palabra == NULL) return 0;

            TipoToken tipo = TOKEN_IDENTIFICADOR;
            if (!es_etiqueta) {
                TipoToken encontrado;
                if (buscar_en_diccionario(dic, palabra, &encontrado)) {
                    tipo = encontrado;
                }
            }
            free(palabra);

            guardar_token(resultado, tipo, &texto[inicio], longitud, linea->numeroLinea, col, resultado->estado_linea);
            continue;
        }

        guardar_token(resultado, TOKEN_DESCONOCIDO, &texto[i], 1, linea->numeroLinea, col, resultado->estado_linea);
        i++;
    }

    guardar_token(resultado, TOKEN_FIN_LINEA, "\\n", 2, linea->numeroLinea, n + 1, resultado->estado_linea);

    for (size_t k = 0; k < resultado->cantidad; k++) {
        resultado->tokens[k].retorno_linea = resultado->estado_linea;
    }

    return resultado->estado_linea;
}

const char *obtener_nombre_tipo_token(TipoToken tipo) {
    switch (tipo) {
        case TOKEN_MNEMONICO:       return "TOKEN_MNEMONICO";
        case TOKEN_REGISTRO:        return "TOKEN_REGISTRO";
        case TOKEN_IDENTIFICADOR:   return "TOKEN_IDENTIFICADOR";
        case TOKEN_NUMERO:          return "TOKEN_NUMERO";
        case TOKEN_COMA:            return "TOKEN_COMA";
        case TOKEN_CORCHETE_ABRE:   return "TOKEN_CORCHETE_ABRE";
        case TOKEN_CORCHETE_CIERRA: return "TOKEN_CORCHETE_CIERRA";
        case TOKEN_OPERADOR:        return "TOKEN_OPERADOR";
        case TOKEN_DIRECTIVA:       return "TOKEN_DIRECTIVA";
        case TOKEN_COMENTARIO:      return "TOKEN_COMENTARIO";
        case TOKEN_FIN_LINEA:       return "TOKEN_FIN_LINEA";
        default:                    return "TOKEN_DESCONOCIDO";
    }
}

const char *describir_paso_flujo(const TokensLinea *resultado, size_t indice) {
    if (resultado == NULL || indice >= resultado->cantidad) return "FIN";

    if (indice == 0 && resultado->tokens[0].tipo == TOKEN_MNEMONICO) {
        return "INICIO_INSTRUCCION -> BUSCAR_PRIMER_OPERANDO";
    }
    if (indice > 0 && resultado->tokens[indice - 1].tipo == TOKEN_MNEMONICO) {
        return "PRIMER_OPERANDO -> ESPERAR_COMA_O_FIN";
    }
    if (resultado->tokens[indice].tipo == TOKEN_COMA) {
        return "COMA_DETECTADA -> BUSCAR_SEGUNDO_OPERANDO";
    }
    if (indice > 0 && resultado->tokens[indice - 1].tipo == TOKEN_COMA) {
        return "SEGUNDO_OPERANDO -> CONTINUAR_O_FIN";
    }
    if (resultado->tokens[indice].tipo == TOKEN_CORCHETE_ABRE) {
        return "DENTRO_DE_CORCHETES";
    }
    if (resultado->tokens[indice].tipo == TOKEN_CORCHETE_CIERRA) {
        return "SALIDA_DE_CORCHETES";
    }
    return "SEGUIMIENTO_NORMAL";
}

void imprimir_tokens_linea(const TokensLinea *resultado) {
    if (resultado == NULL) return;

    for (size_t i = 0; i < resultado->cantidad; i++) {
        const Token *tk = &resultado->tokens[i];
        printf("  [Col %2zu] %-21s -> %-10s (ret_linea=%d | flujo: %s)\n",
               tk->columna,
               obtener_nombre_tipo_token(tk->tipo),
               tk->lexema,
               tk->retorno_linea,
               describir_paso_flujo(resultado, i));
    }
}

void liberar_tokens_linea(TokensLinea *resultado) {
    if (resultado == NULL) return;
    for (size_t i = 0; i < resultado->cantidad; i++) {
        free(resultado->tokens[i].lexema);
        resultado->tokens[i].lexema = NULL;
    }
    resultado->cantidad = 0;
    resultado->estado_linea = 0;
}
