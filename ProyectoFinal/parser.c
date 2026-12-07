#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parser.h"

static void pasar_a_mayusculas(char *dest, const char *src, size_t max_len) {
    size_t i = 0;
    for (; src[i] != '\0' && i < max_len - 1; i++) {
        dest[i] = (char)toupper((unsigned char)src[i]);
    }
    dest[i] = '\0';
}

static bool es_registro_valido_32(const char *cad) {
    const char *regs[] = {"EAX", "ECX", "EDX", "EBX", "ESP", "EBP", "ESI", "EDI"};
    for (int i = 0; i < 8; i++) {
        if (strcmp(cad, regs[i]) == 0) return true;
    }
    return false;
}

static bool es_numero(const char *cad) {
    if (*cad == '-' || *cad == '+') cad++;
    if (!*cad) return false;
    while (*cad) {
        if (!isdigit((unsigned char)*cad)) return false;
        cad++;
    }
    return true;
}

static bool clasificar_operando(const char *lexema, Operando *op) {
    char temp[32];
    pasar_a_mayusculas(temp, lexema, sizeof(temp));

    if (es_registro_valido_32(temp)) {
        op->tipo = OPERANDO_REGISTRO;
        strncpy(op->valor, temp, sizeof(op->valor) - 1);
        op->tamano_bits = 32;
        return true;
    }

    if (es_numero(lexema)) {
        op->tipo = OPERANDO_INMEDIATO;
        strncpy(op->valor, lexema, sizeof(op->valor) - 1);
        op->tamano_bits = 32;
        return true;
    }

    if (lexema[0] == '[') {
        op->tipo = OPERANDO_MEMORIA;
        strncpy(op->valor, lexema, sizeof(op->valor) - 1);
        op->tamano_bits = 32;
        return true;
    }

    if (isalpha((unsigned char)lexema[0]) || lexema[0] == '_') {
        op->tipo = OPERANDO_ETIQUETA;
        strncpy(op->valor, lexema, sizeof(op->valor) - 1);
        op->tamano_bits = 32;
        return true;
    }

    return false;
}

bool parser_analizar_linea(const Token *tokens, int num_tokens, uint32_t num_linea, Instruccion *out_instruccion) {
    if (num_tokens == 0) return false;

    memset(out_instruccion, 0, sizeof(Instruccion));
    out_instruccion->numeroLinea = num_linea;

    int idx = 0;

    // Omitir directivas como BITS 32 para análisis de instrucciones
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

    if (tokens[idx].tipo != TOKEN_INSTRUCCION && tokens[idx].tipo != TOKEN_PALABRA_RESERVADA) {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Se esperaba mnemónico o directiva, se encontro '%s'\n", 
                num_linea, tokens[idx].lexema);
        return false;
    }

    pasar_a_mayusculas(out_instruccion->mnemonico, tokens[idx].lexema, sizeof(out_instruccion->mnemonico));
    idx++;

    if (idx >= num_tokens) {
        out_instruccion->cantidadOperandos = 0;
        return true;
    }

    // Primer operando
    if (!clasificar_operando(tokens[idx].lexema, &out_instruccion->operandos[0])) {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Operando invalido '%s'\n", num_linea, tokens[idx].lexema);
        return false;
    }
    out_instruccion->cantidadOperandos = 1;
    idx++;

    if (idx >= num_tokens) return true;

    // Se requiere una coma si hay un segundo operando
    if (tokens[idx].tipo == TOKEN_SEPARADOR && strcmp(tokens[idx].lexema, ",") == 0) {
        idx++;
        if (idx >= num_tokens) {
            fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Se esperaba operando despues de coma\n", num_linea);
            return false;
        }
        
        if (!clasificar_operando(tokens[idx].lexema, &out_instruccion->operandos[1])) {
            fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Segundo operando invalido '%s'\n", num_linea, tokens[idx].lexema);
            return false;
        }
        out_instruccion->cantidadOperandos = 2;
        idx++;
    } else {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Se esperaba ',' separando operandos, se encontro '%s'\n", 
                num_linea, tokens[idx].lexema);
        return false;
    }

    if (idx < num_tokens) {
        fprintf(stderr, "[ERROR SINTACTICO] Linea %u: Tokens basura al final de la linea ('%s')\n", 
                num_linea, tokens[idx].lexema);
        return false;
    }

    return true;
}
