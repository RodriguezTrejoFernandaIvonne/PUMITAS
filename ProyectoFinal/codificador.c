#include "codificador.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static void copiar_error(char *destino, size_t tam, const char *mensaje) {
    if (destino == NULL || tam == 0) return;
    if (mensaje == NULL) {
        destino[0] = '\0';
        return;
    }
    strncpy(destino, mensaje, tam - 1);
    destino[tam - 1] = '\0';
}

//Tabla de codificacion numerica de registros de 32 bits
int obtener_codigo_registro32(const char *registro) {
    if (registro == NULL) return -1;

    char reg[16];
    size_t i = 0;
    while (registro[i] != '\0' && i + 1 < sizeof(reg)) {
        reg[i] = (char)toupper((unsigned char)registro[i]);
        i++;
    }
    reg[i] = '\0';

    static const struct {
        const char *nombre;
        int codigo;
    } tabla_reg32[] = {
        {"EAX", 0}, // 000
        {"ECX", 1}, // 001
        {"EDX", 2}, // 010
        {"EBX", 3}, // 011
        {"ESP", 4}, // 100
        {"EBP", 5}, // 101
        {"ESI", 6}, // 110
        {"EDI", 7}  // 111
    };

    for (size_t k = 0; k < sizeof(tabla_reg32) / sizeof(tabla_reg32[0]); k++) {
        if (strcmp(reg, tabla_reg32[k].nombre) == 0) {
            return tabla_reg32[k].codigo;
        }
    }

    return -1;
}

// Calcula dinamicamente el byte ModR/M
uint8_t calcular_modrm(uint8_t mod, uint8_t reg, uint8_t rm) {
    return (uint8_t)(((mod & 0x03u) << 6) | ((reg & 0x07u) << 3) | (rm & 0x07u));
}

// Serializa un entero de 32 bits en orden little-endian
static void escribir_imm32_little_endian(uint32_t valor, uint8_t *destino) {
    destino[0] = (uint8_t)(valor & 0xFFu);
    destino[1] = (uint8_t)((valor >> 8) & 0xFFu);
    destino[2] = (uint8_t)((valor >> 16) & 0xFFu);
    destino[3] = (uint8_t)((valor >> 24) & 0xFFu);
}

FormaOperacion clasificar_forma_operacion(const Instruccion *instruccion,
                                          char *razon_error, size_t tam_error) {
    if (instruccion == NULL || instruccion->tipo_sentencia != SENTENCIA_INSTRUCCION) {
        copiar_error(razon_error, tam_error, "Instruccion nula o no valida para codificacion");
        return FORMA_NO_SOPORTADA;
    }

    bool es_mov = (strcmp(instruccion->mnemonico, "MOV") == 0);
    bool es_add = (strcmp(instruccion->mnemonico, "ADD") == 0);
    bool es_sub = (strcmp(instruccion->mnemonico, "SUB") == 0);

    if (!es_mov && !es_add && !es_sub) {
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Mnemonico '%s' aun no soportado para codificacion en la Etapa 4 (solo MOV, ADD y SUB)",
                 instruccion->mnemonico);
        copiar_error(razon_error, tam_error, msg);
        return FORMA_NO_SOPORTADA;
    }

    if (instruccion->cantidadOperandos != 2) {
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Cantidad de operandos no soportada (%zu) para '%s'",
                 instruccion->cantidadOperandos, instruccion->mnemonico);
        copiar_error(razon_error, tam_error, msg);
        return FORMA_NO_SOPORTADA;
    }

    const Operando *dst = &instruccion->operandos[0];
    const Operando *src = &instruccion->operandos[1];

    // Verificar tipos de operando no soportados
    if (dst->tipo == OPERANDO_MEMORIA || src->tipo == OPERANDO_MEMORIA) {
        const char *mem = (dst->tipo == OPERANDO_MEMORIA) ? dst->valor : src->valor;
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Operando de memoria '%s' aun no soportado para codificacion en la Etapa 4",
                 mem);
        copiar_error(razon_error, tam_error, msg);
        return FORMA_NO_SOPORTADA;
    }

    if (dst->tipo == OPERANDO_ETIQUETA || src->tipo == OPERANDO_ETIQUETA) {
        const char *etq = (dst->tipo == OPERANDO_ETIQUETA) ? dst->valor : src->valor;
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Operando de etiqueta '%s' aun no soportado para codificacion en la Etapa 4",
                 etq);
        copiar_error(razon_error, tam_error, msg);
        return FORMA_NO_SOPORTADA;
    }

    if (dst->tipo != OPERANDO_REGISTRO) {
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Combinacion invalida para '%s': el destino '%s' (%s) debe ser un registro",
                 instruccion->mnemonico, dst->valor, obtener_nombre_tipo_operando(dst->tipo));
        copiar_error(razon_error, tam_error, msg);
        return FORMA_NO_SOPORTADA;
    }

    if (dst->tamano != 32 || obtener_codigo_registro32(dst->valor) < 0) {
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Registro destino '%s' (%d bits) no soportado en Etapa 4 (solo registros de 32 bits)",
                 dst->valor, dst->tamano);
        copiar_error(razon_error, tam_error, msg);
        return FORMA_NO_SOPORTADA;
    }

    if (src->tipo == OPERANDO_REGISTRO) {
        if (src->tamano != 32 || obtener_codigo_registro32(src->valor) < 0) {
            char msg[MAX_MENSAJE_ERROR];
            snprintf(msg, sizeof(msg),
                     "Registro fuente '%s' (%d bits) no soportado en Etapa 4 (solo registros de 32 bits)",
                     src->valor, src->tamano);
            copiar_error(razon_error, tam_error, msg);
            return FORMA_NO_SOPORTADA;
        }
        if (es_mov) return FORMA_MOV_REG32_REG32;
        if (es_add) return FORMA_ADD_REG32_REG32;
        return FORMA_SUB_REG32_REG32;
    }

    if (src->tipo == OPERANDO_INMEDIATO) {
        if (!src->tiene_valor_numerico) {
            copiar_error(razon_error, tam_error, "Valor inmediato sin representacion numerica valida");
            return FORMA_NO_SOPORTADA;
        }
        if (es_mov) {
            return FORMA_MOV_REG32_IMM32;
        }
        char msg[MAX_MENSAJE_ERROR];
        snprintf(msg, sizeof(msg),
                 "Combinacion '%s registro, inmediato' aun no soportada en la Etapa 4 (solo %s registro, registro)",
                 instruccion->mnemonico, instruccion->mnemonico);
        copiar_error(razon_error, tam_error, msg);
        return FORMA_NO_SOPORTADA;
    }

    copiar_error(razon_error, tam_error, "Combinacion de operandos no soportada");
    return FORMA_NO_SOPORTADA;
}

bool codificar_instruccion(const Instruccion *instruccion, CodigoMaquina *codigo) {
    if (codigo == NULL) return false;
    memset(codigo, 0, sizeof(*codigo));

    FormaOperacion forma = clasificar_forma_operacion(
        instruccion, codigo->mensajeError, sizeof(codigo->mensajeError)
    );
    codigo->forma = forma;

    if (forma == FORMA_NO_SOPORTADA) {
        return false;
    }

    const Operando *dst = &instruccion->operandos[0];
    const Operando *src = &instruccion->operandos[1];
    int reg_dst = obtener_codigo_registro32(dst->valor);
    if (reg_dst < 0) {
        copiar_error(codigo->mensajeError, sizeof(codigo->mensajeError),
                     "Error interno al obtener codigo del registro destino");
        return false;
    }

    switch (forma) {
        case FORMA_MOV_REG32_IMM32: {
            // Opcode corto IA-32: 0xB8 + rd, seguido de imm32 en little-endian
            uint8_t opcode = (uint8_t)(0xB8u + (uint8_t)reg_dst);
            uint32_t imm32 = (uint32_t)src->valor_numerico;

            codigo->opcode = opcode;
            codigo->usa_modrm = false;
            codigo->bytes[0] = opcode;
            escribir_imm32_little_endian(imm32, &codigo->bytes[1]);
            codigo->longitud = 5;
            return true;
        }

        case FORMA_MOV_REG32_REG32:
        case FORMA_ADD_REG32_REG32:
        case FORMA_SUB_REG32_REG32: {
            int reg_src = obtener_codigo_registro32(src->valor);
            if (reg_src < 0) {
                copiar_error(codigo->mensajeError, sizeof(codigo->mensajeError),
                             "Error interno al obtener codigo del registro fuente");
                return false;
            }

            uint8_t opcode = 0x00u;
            if (forma == FORMA_MOV_REG32_REG32) {
                opcode = 0x89u; // MOV r/m32, r32
            } else if (forma == FORMA_ADD_REG32_REG32) {
                opcode = 0x01u; // ADD r/m32, r32
            } else {
                opcode = 0x29u; // SUB r/m32, r32
            }

            /* mod = 11b (0x03) para direccionamiento directo registro-registro;
               reg = fuente; r/m = destino */
            uint8_t modrm = calcular_modrm(0x03u, (uint8_t)reg_src, (uint8_t)reg_dst);

            codigo->opcode = opcode;
            codigo->usa_modrm = true;
            codigo->modrm = modrm;
            codigo->bytes[0] = opcode;
            codigo->bytes[1] = modrm;
            codigo->longitud = 2;
            return true;
        }

        default:
            copiar_error(codigo->mensajeError, sizeof(codigo->mensajeError),
                         "Forma de codificacion no implementada");
            return false;
    }
}

void imprimir_codigo_hexadecimal(const CodigoMaquina *codigo) {
    if (codigo == NULL || codigo->longitud == 0) return;

    for (size_t i = 0; i < codigo->longitud; i++) {
        if (i > 0) {
            putchar(' ');
        }
        printf("%02X", codigo->bytes[i]);
    }
    putchar('\n');
}

const char *obtener_nombre_forma_operacion(FormaOperacion forma) {
    switch (forma) {
        case FORMA_MOV_REG32_IMM32: return "MOV reg32, imm32";
        case FORMA_MOV_REG32_REG32: return "MOV reg32, reg32";
        case FORMA_ADD_REG32_REG32: return "ADD reg32, reg32";
        case FORMA_SUB_REG32_REG32: return "SUB reg32, reg32";
        default:                    return "NO_SOPORTADA";
    }
}
