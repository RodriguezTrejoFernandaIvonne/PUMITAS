#include "parser.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void copiar_mayusculas(char *destino, size_t tam_destino, const char *origen) {
    if (destino == NULL || tam_destino == 0) return;
    if (origen == NULL) {
        destino[0] = '\0';
        return;
    }
    size_t i = 0;
    while (origen[i] != '\0' && i + 1 < tam_destino) {
        destino[i] = (char)toupper((unsigned char)origen[i]);
        i++;
    }
    destino[i] = '\0';
}

static bool anexar_texto(char *destino, size_t tam_destino, const char *texto) {
    if (destino == NULL || texto == NULL || tam_destino == 0) return false;
    size_t len_actual = strlen(destino);
    size_t len_nuevo = strlen(texto);
    if (len_actual + len_nuevo + 1 > tam_destino) {
        return false;
    }
    memcpy(destino + len_actual, texto, len_nuevo + 1);
    return true;
}

static void registrar_error(Instruccion *inst, size_t columna, const char *mensaje) {
    if (inst == NULL) return;
    inst->tipo_sentencia = SENTENCIA_ERROR_SINTACTICO;
    inst->columnaError = columna;
    if (mensaje != NULL) {
        strncpy(inst->mensajeError, mensaje, sizeof(inst->mensajeError) - 1);
        inst->mensajeError[sizeof(inst->mensajeError) - 1] = '\0';
    } else {
        inst->mensajeError[0] = '\0';
    }
}

static bool es_definicion_etiqueta(const Token *tk) {
    if (tk == NULL || tk->tipo != TOKEN_IDENTIFICADOR || tk->lexema == NULL) {
        return false;
    }
    size_t len = strlen(tk->lexema);
    return (len > 0 && tk->lexema[len - 1] == ':');
}

// Parsea enteros en formato decimal, hexadecimal 0x... o hexadecimal sufijo ...h
static bool parsear_entero_inmediato(const char *lexema, bool negativo, int64_t *salida) {
    if (lexema == NULL || salida == NULL) return false;
    size_t len = strlen(lexema);
    if (len == 0) return false;

    char *fin = NULL;
    unsigned long long magnitud = 0;
    errno = 0;

    if (len > 2 && lexema[0] == '0' && (lexema[1] == 'x' || lexema[1] == 'X')) {
        magnitud = strtoull(lexema + 2, &fin, 16);
        if (errno != 0 || fin == (lexema + 2) || *fin != '\0') return false;
    } else if (len > 1 && (lexema[len - 1] == 'h' || lexema[len - 1] == 'H')) {
        char temporal[64];
        if (len - 1 >= sizeof(temporal)) return false;
        memcpy(temporal, lexema, len - 1);
        temporal[len - 1] = '\0';
        magnitud = strtoull(temporal, &fin, 16);
        if (errno != 0 || fin == temporal || *fin != '\0') return false;
    } else {
        magnitud = strtoull(lexema, &fin, 10);
        if (errno != 0 || fin == lexema || *fin != '\0') return false;
    }

    if (negativo) {
        // Rango valido para entero con signo de 32 bits
        if (magnitud > 2147483648ULL) return false;
        if (magnitud == 2147483648ULL) {
            *salida = -2147483647LL - 1LL;
        } else {
            *salida = -(int64_t)magnitud;
        }
    } else {
        // Rango para entero sin signo de 32 bits
        if (magnitud > 4294967295ULL) return false;
        *salida = (int64_t)magnitud;
    }

    return true;
}

int obtener_tamano_registro(const char *registro) {
    if (registro == NULL) return 0;

    char reg[16];
    copiar_mayusculas(reg, sizeof(reg), registro);

    const char *regs32[] = {"EAX", "EBX", "ECX", "EDX", "ESI", "EDI", "ESP", "EBP"};
    for (size_t i = 0; i < 8; i++) {
        if (strcmp(reg, regs32[i]) == 0) return 32;
    }

    const char *regs16[] = {"AX", "BX", "CX", "DX", "SI", "DI", "SP", "BP"};
    for (size_t i = 0; i < 8; i++) {
        if (strcmp(reg, regs16[i]) == 0) return 16;
    }

    const char *regs8[] = {"AL", "AH", "BL", "BH", "CL", "CH", "DL", "DH"};
    for (size_t i = 0; i < 8; i++) {
        if (strcmp(reg, regs8[i]) == 0) return 8;
    }

    return 0;
}

static int obtener_aridad_esperada(const char *mnemonico) {
    if (strcmp(mnemonico, "MOV") == 0 ||
        strcmp(mnemonico, "ADD") == 0 ||
        strcmp(mnemonico, "SUB") == 0 ||
        strcmp(mnemonico, "CMP") == 0) {
        return 2;
    }
    if (strcmp(mnemonico, "JMP") == 0) {
        return 1;
    }
    return -1;
}

static bool analizar_directiva(Token *tokens, size_t inicio, size_t total, Instruccion *inst) {
    copiar_mayusculas(inst->directiva, sizeof(inst->directiva), tokens[inicio].lexema);
    size_t idx = inicio + 1;

    if (strcmp(inst->directiva, "BITS") == 0) {
        if (idx >= total) {
            registrar_error(inst, tokens[inicio].columna,
                            "La directiva BITS requiere un modo numerico (16, 32 o 64)");
            return false;
        }
        if (tokens[idx].tipo != TOKEN_NUMERO || idx + 1 != total) {
            registrar_error(inst, tokens[idx].columna,
                            "Argumento invalido para la directiva BITS (se esperaba 16, 32 o 64)");
            return false;
        }
        int64_t bits = 0;
        if (!parsear_entero_inmediato(tokens[idx].lexema, false, &bits) ||
            (bits != 16 && bits != 32 && bits != 64)) {
            registrar_error(inst, tokens[idx].columna,
                            "Valor de BITS no valido (solo se admite 16, 32 o 64)");
            return false;
        }
        strncpy(inst->argumento_directiva, tokens[idx].lexema, sizeof(inst->argumento_directiva) - 1);
        inst->tipo_sentencia = SENTENCIA_DIRECTIVA;
        return true;
    }

    if (strcmp(inst->directiva, "SECTION") == 0) {
        if (idx >= total || idx + 1 != total ||
            (tokens[idx].tipo != TOKEN_DIRECTIVA && tokens[idx].tipo != TOKEN_IDENTIFICADOR)) {
            registrar_error(inst, tokens[inicio].columna,
                            "La directiva SECTION requiere un nombre de seccion valido (ej. .text)");
            return false;
        }
        strncpy(inst->argumento_directiva, tokens[idx].lexema, sizeof(inst->argumento_directiva) - 1);
        inst->tipo_sentencia = SENTENCIA_DIRECTIVA;
        return true;
    }

    if (strcmp(inst->directiva, "GLOBAL") == 0 || strcmp(inst->directiva, "EXTERN") == 0) {
        if (idx >= total || idx + 1 != total ||
            tokens[idx].tipo != TOKEN_IDENTIFICADOR || es_definicion_etiqueta(&tokens[idx])) {
            registrar_error(inst, tokens[inicio].columna,
                            "La directiva GLOBAL/EXTERN requiere un unico identificador");
            return false;
        }
        strncpy(inst->argumento_directiva, tokens[idx].lexema, sizeof(inst->argumento_directiva) - 1);
        inst->tipo_sentencia = SENTENCIA_DIRECTIVA;
        return true;
    }

    // Directivas de datos u otras directivas
    inst->argumento_directiva[0] = '\0';
    for (size_t k = idx; k < total; k++) {
        if (k > idx) {
            anexar_texto(inst->argumento_directiva, sizeof(inst->argumento_directiva), " ");
        }
        anexar_texto(inst->argumento_directiva, sizeof(inst->argumento_directiva), tokens[k].lexema);
    }
    inst->tipo_sentencia = SENTENCIA_DIRECTIVA;
    return true;
}

static bool parsear_operando_memoria(Token *tokens, size_t total, size_t *idx,
                                     Operando *op, Instruccion *inst) {
    size_t col_apertura = tokens[*idx].columna;
    (*idx)++; 

    if (*idx >= total) {
        registrar_error(inst, col_apertura,
                        "Estructura de memoria incompleta: falta expresion y corchete de cierre ']'");
        return false;
    }

    if (tokens[*idx].tipo == TOKEN_CORCHETE_CIERRA) {
        registrar_error(inst, tokens[*idx].columna,
                        "Operando de memoria vacio '[]': se esperaba registro, numero o expresion");
        return false;
    }

    char expr[MAX_VALOR_OPERANDO];
    expr[0] = '\0';
    if (!anexar_texto(expr, sizeof(expr), "[")) {
        registrar_error(inst, col_apertura, "Expresion de memoria demasiado larga");
        return false;
    }

    bool esperando_termino = true;
    bool cerro_corchete = false;

    while (*idx < total) {
        Token *tk = &tokens[*idx];

        if (tk->tipo == TOKEN_CORCHETE_CIERRA) {
            if (esperando_termino) {
                registrar_error(inst, tk->columna,
                                "Operador sin operando derecho antes de ']' en direccionamiento de memoria");
                return false;
            }
            if (!anexar_texto(expr, sizeof(expr), "]")) {
                registrar_error(inst, tk->columna, "Expresion de memoria demasiado larga");
                return false;
            }
            (*idx)++;
            cerro_corchete = true;
            break;
        }

        if (tk->tipo == TOKEN_CORCHETE_ABRE) {
            registrar_error(inst, tk->columna,
                            "Corchete '[' anidado no permitido en operando de memoria");
            return false;
        }

        if (tk->tipo == TOKEN_COMA) {
            registrar_error(inst, tk->columna,
                            "Coma inesperada dentro de corchetes: falta cerrar ']'");
            return false;
        }

        if (esperando_termino) {
            // Permitir signo unario + o - antes de un numero dentro de corchetes
            if (tk->tipo == TOKEN_OPERADOR &&
                (strcmp(tk->lexema, "+") == 0 || strcmp(tk->lexema, "-") == 0)) {
                if (*idx + 1 >= total || tokens[*idx + 1].tipo != TOKEN_NUMERO) {
                    registrar_error(inst, tk->columna,
                                    "Se esperaba un numero despues del operador en la expresion de memoria");
                    return false;
                }
                if (!anexar_texto(expr, sizeof(expr), tk->lexema)) {
                    registrar_error(inst, tk->columna, "Expresion de memoria demasiado larga");
                    return false;
                }
                (*idx)++;
                tk = &tokens[*idx];
            }

            if (tk->tipo == TOKEN_REGISTRO) {
                char reg_mayus[16];
                copiar_mayusculas(reg_mayus, sizeof(reg_mayus), tk->lexema);
                if (!anexar_texto(expr, sizeof(expr), reg_mayus)) {
                    registrar_error(inst, tk->columna, "Expresion de memoria demasiado larga");
                    return false;
                }
                esperando_termino = false;
                (*idx)++;
            } else if (tk->tipo == TOKEN_NUMERO) {
                if (!anexar_texto(expr, sizeof(expr), tk->lexema)) {
                    registrar_error(inst, tk->columna, "Expresion de memoria demasiado larga");
                    return false;
                }
                esperando_termino = false;
                (*idx)++;
            } else if (tk->tipo == TOKEN_IDENTIFICADOR && !es_definicion_etiqueta(tk)) {
                if (!anexar_texto(expr, sizeof(expr), tk->lexema)) {
                    registrar_error(inst, tk->columna, "Expresion de memoria demasiado larga");
                    return false;
                }
                esperando_termino = false;
                (*idx)++;
            } else {
                char msg[MAX_MENSAJE_ERROR];
                snprintf(msg, sizeof(msg),
                         "Token invalido '%s' dentro de operando de memoria", tk->lexema);
                registrar_error(inst, tk->columna, msg);
                return false;
            }
        } else {
            if (tk->tipo == TOKEN_OPERADOR &&
                (strcmp(tk->lexema, "+") == 0 ||
                 strcmp(tk->lexema, "-") == 0 ||
                 strcmp(tk->lexema, "*") == 0)) {
                if (!anexar_texto(expr, sizeof(expr), tk->lexema)) {
                    registrar_error(inst, tk->columna, "Expresion de memoria demasiado larga");
                    return false;
                }
                esperando_termino = true;
                (*idx)++;
            } else {
                char msg[MAX_MENSAJE_ERROR];
                snprintf(msg, sizeof(msg),
                         "Se esperaba operador (+, -, *) o ']' en direccionamiento de memoria, se encontro '%s'",
                         tk->lexema);
                registrar_error(inst, tk->columna, msg);
                return false;
            }
        }
    }

    if (!cerro_corchete) {
        registrar_error(inst, col_apertura,
                        "Estructura de memoria incompleta: falta corchete de cierre ']'");
        return false;
    }

    op->tipo = OPERANDO_MEMORIA;
    strncpy(op->valor, expr, sizeof(op->valor) - 1);
    op->valor[sizeof(op->valor) - 1] = '\0';
    op->tamano = 0; // Tamano implicito cuando no hay calificador de tamano
    op->valor_numerico = 0;
    op->tiene_valor_numerico = false;
    return true;
}

static bool parsear_operando(Token *tokens, size_t total, size_t *idx,
                             Operando *op, Instruccion *inst) {
    if (*idx >= total) {
        registrar_error(inst, 1, "Se esperaba un operando");
        return false;
    }

    memset(op, 0, sizeof(*op));
    Token *tk = &tokens[*idx];

    if (tk->tipo == TOKEN_REGISTRO) {
        op->tipo = OPERANDO_REGISTRO;
        copiar_mayusculas(op->valor, sizeof(op->valor), tk->lexema);
        op->tamano = obtener_tamano_registro(op->valor);
        op->tiene_valor_numerico = false;
        (*idx)++;
        return true;
    }

    if (tk->tipo == TOKEN_NUMERO) {
        int64_t val = 0;
        if (!parsear_entero_inmediato(tk->lexema, false, &val)) {
            char msg[MAX_MENSAJE_ERROR];
            snprintf(msg, sizeof(msg),
                     "Valor inmediato '%s' fuera de rango para 32 bits o mal formado", tk->lexema);
            registrar_error(inst, tk->columna, msg);
            return false;
        }
        op->tipo = OPERANDO_INMEDIATO;
        strncpy(op->valor, tk->lexema, sizeof(op->valor) - 1);
        op->valor[sizeof(op->valor) - 1] = '\0';
        op->tamano = 32;
        op->valor_numerico = val;
        op->tiene_valor_numerico = true;
        (*idx)++;
        return true;
    }

    if (tk->tipo == TOKEN_OPERADOR &&
        (strcmp(tk->lexema, "-") == 0 || strcmp(tk->lexema, "+") == 0)) {
        bool negativo = (strcmp(tk->lexema, "-") == 0);
        size_t col_signo = tk->columna;
        if (*idx + 1 >= total || tokens[*idx + 1].tipo != TOKEN_NUMERO) {
            registrar_error(inst, col_signo,
                            "Se esperaba un numero inmediato despues del signo");
            return false;
        }
        Token *tk_num = &tokens[*idx + 1];
        int64_t val = 0;
        if (!parsear_entero_inmediato(tk_num->lexema, negativo, &val)) {
            char msg[MAX_MENSAJE_ERROR];
            snprintf(msg, sizeof(msg),
                     "Valor inmediato con signo '%s%s' fuera de rango de 32 bits",
                     tk->lexema, tk_num->lexema);
            registrar_error(inst, col_signo, msg);
            return false;
        }
        op->tipo = OPERANDO_INMEDIATO;
        snprintf(op->valor, sizeof(op->valor), "%s%s", tk->lexema, tk_num->lexema);
        op->tamano = 32;
        op->valor_numerico = val;
        op->tiene_valor_numerico = true;
        *idx += 2;
        return true;
    }

    if (tk->tipo == TOKEN_CORCHETE_ABRE) {
        return parsear_operando_memoria(tokens, total, idx, op, inst);
    }

    if (tk->tipo == TOKEN_IDENTIFICADOR && !es_definicion_etiqueta(tk)) {
        op->tipo = OPERANDO_ETIQUETA;
        strncpy(op->valor, tk->lexema, sizeof(op->valor) - 1);
        op->valor[sizeof(op->valor) - 1] = '\0';
        op->tamano = 0;
        op->tiene_valor_numerico = false;
        (*idx)++;
        return true;
    }

    char msg[MAX_MENSAJE_ERROR];
    if (tk->tipo == TOKEN_COMA) {
        snprintf(msg, sizeof(msg), "Separador ',' inesperado: falta operando");
    } else if (tk->tipo == TOKEN_CORCHETE_CIERRA) {
        snprintf(msg, sizeof(msg), "Corchete de cierre ']' sin apertura previa");
    } else {
        snprintf(msg, sizeof(msg), "Operando invalido o inesperado: '%s'", tk->lexema);
    }
    registrar_error(inst, tk->columna, msg);
    return false;
}

bool analizar_instruccion(Token *tokens, size_t cantidad, Instruccion *instruccion) {
    if (instruccion == NULL) return false;
    memset(instruccion, 0, sizeof(*instruccion));

    if (tokens == NULL || cantidad == 0) {
        instruccion->tipo_sentencia = SENTENCIA_VACIA;
        return false;
    }

    instruccion->numeroLinea = tokens[0].numeroLinea;

    if (tokens[0].retorno_linea < 0) {
        registrar_error(instruccion, 1,
                        "La linea excede el limite maximo de tokens soportados");
        return false;
    }

    // Determinar tokens
    size_t total_efectivos = 0;
    while (total_efectivos < cantidad) {
        TipoToken t = tokens[total_efectivos].tipo;
        if (t == TOKEN_COMENTARIO || t == TOKEN_FIN_LINEA) {
            break;
        }
        if (t == TOKEN_DESCONOCIDO) {
            char msg[MAX_MENSAJE_ERROR];
            snprintf(msg, sizeof(msg),
                     "Token lexico desconocido '%s' en la instruccion",
                     tokens[total_efectivos].lexema);
            registrar_error(instruccion, tokens[total_efectivos].columna, msg);
            return false;
        }
        total_efectivos++;
    }

    if (total_efectivos == 0) {
        instruccion->tipo_sentencia = SENTENCIA_VACIA;
        return false;
    }

    size_t idx = 0;

    //Etiqueta opcional al inicio de la linea
    if (es_definicion_etiqueta(&tokens[idx])) {
        size_t len = strlen(tokens[idx].lexema);
        if (len <= 1) {
            registrar_error(instruccion, tokens[idx].columna, "Etiqueta vacia invalida");
            return false;
        }
        size_t copia_len = (len - 1 < sizeof(instruccion->etiqueta) - 1)
                               ? (len - 1)
                               : (sizeof(instruccion->etiqueta) - 1);
        memcpy(instruccion->etiqueta, tokens[idx].lexema, copia_len);
        instruccion->etiqueta[copia_len] = '\0';
        idx++;

        if (idx == total_efectivos) {
            instruccion->tipo_sentencia = SENTENCIA_ETIQUETA;
            return false;
        }
    }

    //Directivas del ensamblador
    if (tokens[idx].tipo == TOKEN_DIRECTIVA) {
        analizar_directiva(tokens, idx, total_efectivos, instruccion);
        return false;
    }

    //Identificacion del mnemonico
    if (tokens[idx].tipo != TOKEN_MNEMONICO) {
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Se esperaba un mnemonico valido, se encontro '%s'",
                 tokens[idx].lexema);
        registrar_error(instruccion, tokens[idx].columna, msg);
        return false;
    }

    copiar_mayusculas(instruccion->mnemonico, sizeof(instruccion->mnemonico), tokens[idx].lexema);
    size_t col_mnemonico = tokens[idx].columna;
    idx++;

    //Analisis y clasificacion de operandos
    while (idx < total_efectivos) {
        if (instruccion->cantidadOperandos >= MAX_OPERANDOS_INST) {
            registrar_error(instruccion, tokens[idx].columna,
                            "Exceso de operandos en la instruccion (maximo 2)");
            return false;
        }

        Operando op;
        if (!parsear_operando(tokens, total_efectivos, &idx, &op, instruccion)) {
            return false;
        }

        instruccion->operandos[instruccion->cantidadOperandos++] = op;

        if (idx < total_efectivos) {
            if (tokens[idx].tipo != TOKEN_COMA) {
                char msg[MAX_MENSAJE_ERROR];
                snprintf(msg, sizeof(msg),
                         "Separador incorrecto: se esperaba ',' antes de '%s'",
                         tokens[idx].lexema);
                registrar_error(instruccion, tokens[idx].columna, msg);
                return false;
            }
            size_t col_coma = tokens[idx].columna;
            idx++;

            if (idx >= total_efectivos) {
                registrar_error(instruccion, col_coma,
                                "Instruccion incompleta: falta operando despues de la coma ','");
                return false;
            }

            if (instruccion->cantidadOperandos >= MAX_OPERANDOS_INST) {
                registrar_error(instruccion, col_coma,
                                "Demasiados operandos: separador ',' sobrante");
                return false;
            }
        }
    }

    //Valida la cantidad esperada de operandos
    int esperados = obtener_aridad_esperada(instruccion->mnemonico);
    if (esperados >= 0 && (size_t)esperados != instruccion->cantidadOperandos) {
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "La instruccion '%s' requiere %d operando(s), pero se encontraron %zu",
                 instruccion->mnemonico, esperados, instruccion->cantidadOperandos);
        registrar_error(instruccion, col_mnemonico, msg);
        return false;
    }

    instruccion->tipo_sentencia = SENTENCIA_INSTRUCCION;
    return true;
}

const char *obtener_nombre_tipo_operando(TipoOperando tipo) {
    switch (tipo) {
        case OPERANDO_REGISTRO:  return "REGISTRO";
        case OPERANDO_INMEDIATO: return "INMEDIATO";
        case OPERANDO_MEMORIA:   return "MEMORIA";
        case OPERANDO_ETIQUETA:  return "ETIQUETA";
        default:                 return "DESCONOCIDO";
    }
}

const char *obtener_nombre_tipo_sentencia(TipoSentencia tipo) {
    switch (tipo) {
        case SENTENCIA_VACIA:            return "VACIA/COMENTARIO";
        case SENTENCIA_DIRECTIVA:        return "DIRECTIVA";
        case SENTENCIA_ETIQUETA:         return "ETIQUETA";
        case SENTENCIA_INSTRUCCION:      return "INSTRUCCION";
        case SENTENCIA_ERROR_SINTACTICO: return "ERROR_SINTACTICO";
        default:                         return "DESCONOCIDA";
    }
}

void imprimir_instruccion(const Instruccion *instruccion) {
    if (instruccion == NULL) return;

    if (instruccion->etiqueta[0] != '\0') {
        printf("  Etiqueta asociada: %s\n", instruccion->etiqueta);
    }

    printf("  [Parser] Mnemonico: %-5s | Operandos: %zu\n",
           instruccion->mnemonico, instruccion->cantidadOperandos);

    for (size_t i = 0; i < instruccion->cantidadOperandos; i++) {
        const Operando *op = &instruccion->operandos[i];
        const char *rol = (instruccion->cantidadOperandos == 2)
                              ? (i == 0 ? "Destino" : "Fuente ")
                              : "Unico  ";

        if (op->tipo == OPERANDO_INMEDIATO && op->tiene_valor_numerico) {
            printf("    Op %zu (%s): %-9s | valor=%-12s (dec=%lld) | tam=%d bits\n",
                   i + 1, rol, obtener_nombre_tipo_operando(op->tipo),
                   op->valor, (long long)op->valor_numerico, op->tamano);
        } else if (op->tamano > 0) {
            printf("    Op %zu (%s): %-9s | valor=%-12s | tam=%d bits\n",
                   i + 1, rol, obtener_nombre_tipo_operando(op->tipo),
                   op->valor, op->tamano);
        } else {
            printf("    Op %zu (%s): %-9s | valor=%-12s | tam=implicito\n",
                   i + 1, rol, obtener_nombre_tipo_operando(op->tipo),
                   op->valor);
        }
    }
}
