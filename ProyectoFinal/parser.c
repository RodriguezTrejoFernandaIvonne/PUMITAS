#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parser.h"

/* Convierte una cadena a mayusculas para normalizar mnemonicos y registros */
static void pasar_a_mayusculas(char *dest, const char *src, size_t max_len) {
    size_t i = 0;
    for (; src[i] != '\0' && i < max_len - 1; i++) {
        dest[i] = (char)toupper((unsigned char)src[i]);
    }
    dest[i] = '\0';
}

/* Verifica si la cadena corresponde a un registro de proposito general de 32 bits */
static bool es_registro_valido_32(const char *cad) {
    const char *regs[] = {"EAX", "ECX", "EDX", "EBX", "ESP", "EBP", "ESI", "EDI"};
    for (int i = 0; i < 8; i++) {
        if (strcmp(cad, regs[i]) == 0) return true;
    }
    return false;
}

/* Verifica si la cadena representa un numero entero valido */
static bool es_numero(const char *cad) {
    if (*cad == '-' || *cad == '+') cad++;
    if (!*cad) return false;
    while (*cad) {
        if (!isdigit((unsigned char)*cad)) return false;
        cad++;
    }
    return true;
}

/* Clasifica un operando individual y asigna su tipo, valor y ancho en bits */
static bool clasificar_operando(const char *lexema, Operando *op) {
    char temp[32];
    pasar_a_mayusculas(temp, lexema, sizeof(temp));

    // Operando de tipo registro IA-32
    if (es_registro_valido_32(temp)) {
        op->tipo = OPERANDO_REGISTRO;
        strncpy(op->valor, temp, sizeof(op->valor) - 1);
        op->valor[sizeof(op->valor) - 1] = '\0';
        op->tamano_bits = 32;
        return true;
    }

    // Operando de tipo valor inmediato
    if (es_numero(lexema)) {
        op->tipo = OPERANDO_INMEDIATO;
        strncpy(op->valor, lexema, sizeof(op->valor) - 1);
        op->valor[sizeof(op->valor) - 1] = '\0';
        op->tamano_bits = 32;
        return true;
    }

    // Operando de tipo direccionamiento a memoria
    if (lexema[0] == '[') {
        op->tipo = OPERANDO_MEMORIA;
        strncpy(op->valor, lexema, sizeof(op->valor) - 1);
        op->valor[sizeof(op->valor) - 1] = '\0';
        op->tamano_bits = 32;
        return true;
    }

    // Operando de tipo etiqueta o identificador
    if (isalpha((unsigned char)lexema[0]) || lexema[0] == '_') {
        op->tipo = OPERANDO_ETIQUETA;
        strncpy(op->valor, lexema, sizeof(op->valor) - 1);
        op->valor[sizeof(op->valor) - 1] = '\0';
        op->tamano_bits = 32;
        return true;
    }

    return false;
}

/* Analiza la secuencia de tokens de una linea y construye la estructura Instruccion */
bool parser_analizar_linea(const Token *tokens, int num_tokens, uint32_t num_linea, Instruccion *out_instruccion) {
    // Descartar tokens de fin de linea o comentarios al final del arreglo
    while (num_tokens > 0 && (tokens[num_tokens - 1].tipo == TOKEN_FIN_LINEA ||
                              tokens[num_tokens - 1].tipo == TOKEN_COMENTARIO)) {
        num_tokens--;
    }
    if (num_tokens == 0) return false;

    memset(out_instruccion, 0, sizeof(Instruccion));
    out_instruccion->numeroLinea = num_linea;

    int idx = 0;

    /* Omitir directivas como BITS 32 para el analisis de instrucciones */
    if (tokens[idx].tipo == TOKEN_DIRECTIVA) {
        char dir_temp[32];
        pasar_a_mayusculas(dir_temp, tokens[idx].lexema, sizeof(dir_temp));
        if (strcmp(dir_temp, "BITS") == 0) {
            strncpy(out_instruccion->mnemonico, "BITS", sizeof(out_instruccion->mnemonico) - 1);
            if (num_tokens > 1) {
                clasificar_operando(tokens[1].lexema, &out_instruccion->operandos[0]);
                out_instruccion->cantidadOperandos = 1;
            }
            return true;
        }
    }

    // Validar que la linea comience con un mnemonico valido
    if (tokens[idx].tipo != TOKEN_MNEMONICO) {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Se esperaba mnemonico o directiva, se encontro '%s'\n",
                num_linea, tokens[idx].lexema);
        return false;
    }

    pasar_a_mayusculas(out_instruccion->mnemonico, tokens[idx].lexema, sizeof(out_instruccion->mnemonico));
    idx++;

    // Verificar que la instruccion no este incompleta (sin operandos)
    if (idx >= num_tokens) {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Instruccion '%s' incompleta (faltan operandos)\n",
                num_linea, out_instruccion->mnemonico);
        return false;
    }

    /* Procesamiento del primer operando (destino) */
    if (tokens[idx].tipo == TOKEN_CORCHETE_ABRE) {
        char mem_buf[32] = "[";
        idx++;
        bool cerrado = false;
        while (idx < num_tokens) {
            if (tokens[idx].tipo == TOKEN_CORCHETE_CIERRA) {
                strncat(mem_buf, "]", sizeof(mem_buf) - strlen(mem_buf) - 1);
                cerrado = true;
                idx++;
                break;
            }
            strncat(mem_buf, tokens[idx].lexema, sizeof(mem_buf) - strlen(mem_buf) - 1);
            idx++;
        }
        if (!cerrado || strlen(mem_buf) <= 2) {
            fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Corchete '[' sin cerrar\n", num_linea);
            return false;
        }
        clasificar_operando(mem_buf, &out_instruccion->operandos[0]);
    } else {
        if (!clasificar_operando(tokens[idx].lexema, &out_instruccion->operandos[0])) {
            fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Operando invalido '%s'\n", num_linea, tokens[idx].lexema);
            return false;
        }
        idx++;
    }
    out_instruccion->cantidadOperandos = 1;

    if (idx >= num_tokens) {
    if (strcmp(out_instruccion->mnemonico, "MOV") == 0 ||
        strcmp(out_instruccion->mnemonico, "ADD") == 0 ||
        strcmp(out_instruccion->mnemonico, "SUB") == 0) {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: La instruccion '%s' requiere 2 operandos\n",
                num_linea, out_instruccion->mnemonico);
        return false;
    }
    return true;
}

    /* Procesamiento del segundo operando (fuente) separado por coma */
    if (tokens[idx].tipo == TOKEN_COMA) {
        idx++;
        if (idx >= num_tokens) {
            fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Se esperaba operando despues de coma\n", num_linea);
            return false;
        }

        // Agrupar tokens entre corchetes '[' ... ']' como operando de memoria
        if (tokens[idx].tipo == TOKEN_CORCHETE_ABRE) {
            char mem_buf[32] = "[";
            idx++;
            bool cerrado = false;
            while (idx < num_tokens) {
                if (tokens[idx].tipo == TOKEN_CORCHETE_CIERRA) {
                    strncat(mem_buf, "]", sizeof(mem_buf) - strlen(mem_buf) - 1);
                    cerrado = true;
                    idx++;
                    break;
                }
                strncat(mem_buf, tokens[idx].lexema, sizeof(mem_buf) - strlen(mem_buf) - 1);
                idx++;
            }
            if (!cerrado) {
                fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Corchete '[' sin cerrar\n", num_linea);
                return false;
            }
            clasificar_operando(mem_buf, &out_instruccion->operandos[1]);
        } else {
            if (!clasificar_operando(tokens[idx].lexema, &out_instruccion->operandos[1])) {
                fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Segundo operando invalido '%s'\n", num_linea, tokens[idx].lexema);
                return false;
            }
            idx++;
        }
        out_instruccion->cantidadOperandos = 2;
    } else {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Se esperaba ',' separando operandos, se encontro '%s'\n",
                num_linea, tokens[idx].lexema);
        return false;
    }

    // Verificar que no existan tokens sobrantes al final de la linea
    if (idx < num_tokens) {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Tokens basura al final de la linea ('%s')\n",
                num_linea, tokens[idx].lexema);
        return false;
    }

    return true;
}
