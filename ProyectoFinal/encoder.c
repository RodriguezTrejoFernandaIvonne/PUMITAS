#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "encoder.h"

static int obtener_codigo_registro(const char *reg) {
    if (strcmp(reg, "EAX") == 0) return 0;
    if (strcmp(reg, "ECX") == 0) return 1;
    if (strcmp(reg, "EDX") == 0) return 2;
    if (strcmp(reg, "EBX") == 0) return 3;
    if (strcmp(reg, "ESP") == 0) return 4;
    if (strcmp(reg, "EBP") == 0) return 5;
    if (strcmp(reg, "ESI") == 0) return 6;
    if (strcmp(reg, "EDI") == 0) return 7;
    return -1;
}

bool encoder_codificar_instruccion(const Instruccion *inst, CodigoMaquina *out_codigo) {
    if (!inst || !out_codigo) return false;

    memset(out_codigo, 0, sizeof(CodigoMaquina));

    // Omitir directiva BITS 32 (no genera opcodes)
    if (strcmp(inst->mnemonico, "BITS") == 0) {
        out_codigo->longitud = 0;
        return true;
    }

    // Formato 1: MOV reg32, imm32
    if (strcmp(inst->mnemonico, "MOV") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_INMEDIATO) {
        
        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        if (reg_dst == -1) return false;

        uint32_t inm = (uint32_t)strtoul(inst->operandos[1].valor, NULL, 0);

        out_codigo->bytes[0] = (uint8_t)(0xB8 + reg_dst);
        out_codigo->bytes[1] = (uint8_t)(inm & 0xFF);
        out_codigo->bytes[2] = (uint8_t)((inm >> 8) & 0xFF);
        out_codigo->bytes[3] = (uint8_t)((inm >> 16) & 0xFF);
        out_codigo->bytes[4] = (uint8_t)((inm >> 24) & 0xFF);
        out_codigo->longitud = 5;
        return true;
    }

    // Formato 2: MOV r/m32, r32
    if (strcmp(inst->mnemonico, "MOV") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_REGISTRO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        int reg_src = obtener_codigo_registro(inst->operandos[1].valor);
        if (reg_dst == -1 || reg_src == -1) return false;

        uint8_t mod = 0x03;
        uint8_t modrm = (mod << 6) | ((reg_src & 0x07) << 3) | (reg_dst & 0x07);

        out_codigo->bytes[0] = 0x89;
        out_codigo->bytes[1] = modrm;
        out_codigo->longitud = 2;
        return true;
    }

    // Formato 3: ADD r/m32, r32
    if (strcmp(inst->mnemonico, "ADD") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_REGISTRO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        int reg_src = obtener_codigo_registro(inst->operandos[1].valor);
        if (reg_dst == -1 || reg_src == -1) return false;

        uint8_t mod = 0x03;
        uint8_t modrm = (mod << 6) | ((reg_src & 0x07) << 3) | (reg_dst & 0x07);

        out_codigo->bytes[0] = 0x01;
        out_codigo->bytes[1] = modrm;
        out_codigo->longitud = 2;
        return true;
    }

    // Formato 4: SUB r/m32, r32
    if (strcmp(inst->mnemonico, "SUB") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_REGISTRO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        int reg_src = obtener_codigo_registro(inst->operandos[1].valor);
        if (reg_dst == -1 || reg_src == -1) return false;

        uint8_t mod = 0x03;
        uint8_t modrm = (mod << 6) | ((reg_src & 0x07) << 3) | (reg_dst & 0x07);

        out_codigo->bytes[0] = 0x29;
        out_codigo->bytes[1] = modrm;
        out_codigo->longitud = 2;
        return true;
    }

    // Error: Combinación sintáctica no soportada por el codificador actual
    fprintf(stderr, "[ERROR CODIFICACION] Linea %u: Forma de operacion no soportada para mnemónico '%s'\n", 
            inst->numeroLinea, inst->mnemonico);
    return false;
}
