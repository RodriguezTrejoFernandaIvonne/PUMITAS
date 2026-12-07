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
//NUEVO: Función auxiliar para escribir un entero de 32 bits en orden little-endian
static void escribir_u32_le(uint8_t *dest, uint32_t val) {
    dest[0] = (uint8_t)(val & 0xFF);
    dest[1] = (uint8_t)((val >> 8) & 0xFF);
    dest[2] = (uint8_t)((val >> 16) & 0xFF);
    dest[3] = (uint8_t)((val >> 24) & 0xFF);
}

//NUEVO: Devuelve el segundo byte del opcode 0F 8x para saltos condicionales rel32
static uint8_t obtener_opcode_jcc_rel32(const char *mnem) {
    if (strcmp(mnem, "JE") == 0 || strcmp(mnem, "JZ") == 0)   return 0x84;
    if (strcmp(mnem, "JNE") == 0 || strcmp(mnem, "JNZ") == 0) return 0x85;
    if (strcmp(mnem, "JL") == 0)  return 0x8C;
    if (strcmp(mnem, "JGE") == 0) return 0x8D;
    if (strcmp(mnem, "JLE") == 0) return 0x8E;
    if (strcmp(mnem, "JG") == 0)  return 0x8F;
    return 0x00;
}


bool encoder_codificar_instruccion(const Instruccion *inst, CodigoMaquina *out_codigo) {
    if (!inst || !out_codigo) return false;

    memset(out_codigo, 0, sizeof(CodigoMaquina));

    // NUEVO: Se añade un or para permitir que las instrucciones de directiva como "BITS" no generen código máquina
    if (inst->mnemonico[0] == '\0' || strcmp(inst->mnemonico, "BITS") == 0) {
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
        //NUEVO: Codificación de MOV reg32, imm32 con opcode 0xB8 + reg
        out_codigo->bytes[0] = (uint8_t)(0xB8 + reg_dst);
        escribir_u32_le(&out_codigo->bytes[1], inm);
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

        //NUEVO: SE ELIMINA EL FORMATO 2 DE MOV r/m32, r32 PARA SIMPLIFICAR EL CODIFICADOR

        out_codigo->bytes[0] = 0x89;
        //NUEVO: Se añade el ModR/M byte para MOV r/m32, r32 de aqui en cada formato...
        out_codigo->bytes[1] = (uint8_t)((0x03 << 6) | ((reg_src & 0x07) << 3) | (reg_dst & 0x07));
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


        out_codigo->bytes[0] = 0x01;
        out_codigo->bytes[1] = (uint8_t)((0x03 << 6) | ((reg_src & 0x07) << 3) | (reg_dst & 0x07));
        out_codigo->longitud = 2;
        return true;
    }

    // NUEVO: Formato 4: ADD reg32, imm32  (05 id para EAX; 81 /0 id para otros registros)
    if (strcmp(inst->mnemonico, "ADD") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_INMEDIATO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        if (reg_dst == -1) return false;

        uint32_t inm = (uint32_t)strtoul(inst->operandos[1].valor, NULL, 0);
        if (reg_dst == 0) {
            out_codigo->bytes[0] = 0x05;
            escribir_u32_le(&out_codigo->bytes[1], inm);
            out_codigo->longitud = 5;
        } else {
            out_codigo->bytes[0] = 0x81;
            out_codigo->bytes[1] = (uint8_t)(0xC0 | (reg_dst & 0x07));
            escribir_u32_le(&out_codigo->bytes[2], inm);
            out_codigo->longitud = 6;
        }
        return true;
    }

    // Formato 5: SUB r/m32, r32
    if (strcmp(inst->mnemonico, "SUB") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_REGISTRO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        int reg_src = obtener_codigo_registro(inst->operandos[1].valor);
        if (reg_dst == -1 || reg_src == -1) return false;

        out_codigo->bytes[0] = 0x29;
        out_codigo->bytes[1] = (uint8_t)((0x03 << 6) | ((reg_src & 0x07) << 3) | (reg_dst & 0x07));
        out_codigo->longitud = 2;
        return true;
    }
    //NUEVO: Formato 6: SUB reg32, imm32  (2D id para EAX; 81 /5 id para otros registros)
    if (strcmp(inst->mnemonico, "SUB") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_INMEDIATO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        if (reg_dst == -1) return false;

        uint32_t inm = (uint32_t)strtoul(inst->operandos[1].valor, NULL, 0);
        if (reg_dst == 0) {
            out_codigo->bytes[0] = 0x2D;
            escribir_u32_le(&out_codigo->bytes[1], inm);
            out_codigo->longitud = 5;
        } else {
            out_codigo->bytes[0] = 0x81;
            out_codigo->bytes[1] = (uint8_t)(0xE8 | (reg_dst & 0x07));
            escribir_u32_le(&out_codigo->bytes[2], inm);
            out_codigo->longitud = 6;
        }
        return true;
    }

    // NUEVO: Formato 7: CMP r/m32, r32  (39 /r)
    if (strcmp(inst->mnemonico, "CMP") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_REGISTRO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        int reg_src = obtener_codigo_registro(inst->operandos[1].valor);
        if (reg_dst == -1 || reg_src == -1) return false;

        out_codigo->bytes[0] = 0x39;
        out_codigo->bytes[1] = (uint8_t)((0x03 << 6) | ((reg_src & 0x07) << 3) | (reg_dst & 0x07));
        out_codigo->longitud = 2;
        return true;
    }

    // NUEVO: Formato 8: CMP reg32, imm32  (3D id para EAX; 81 /7 id para otros registros)
    if (strcmp(inst->mnemonico, "CMP") == 0 &&
        inst->cantidadOperandos == 2 &&
        inst->operandos[0].tipo == OPERANDO_REGISTRO &&
        inst->operandos[1].tipo == OPERANDO_INMEDIATO) {

        int reg_dst = obtener_codigo_registro(inst->operandos[0].valor);
        if (reg_dst == -1) return false;

        uint32_t inm = (uint32_t)strtoul(inst->operandos[1].valor, NULL, 0);
        if (reg_dst == 0) {
            out_codigo->bytes[0] = 0x3D;
            escribir_u32_le(&out_codigo->bytes[1], inm);
            out_codigo->longitud = 5;
        } else {
            out_codigo->bytes[0] = 0x81;
            out_codigo->bytes[1] = (uint8_t)(0xF8 | (reg_dst & 0x07));
            escribir_u32_le(&out_codigo->bytes[2], inm);
            out_codigo->longitud = 6;
        }
        return true;
    }

    // NUEVO: Formato 9: JMP etiqueta  (E9 rel32 por defecto; EB rel8 si se especifica SHORT)
    if (strcmp(inst->mnemonico, "JMP") == 0 &&
        inst->cantidadOperandos == 1 &&
        inst->operandos[0].tipo == OPERANDO_ETIQUETA) {

        if (inst->operandos[0].tamano_bits == 8) {
            out_codigo->bytes[0] = 0xEB;
            out_codigo->bytes[1] = 0x00; // reservado para desplazamiento rel8
            out_codigo->longitud = 2;
            out_codigo->tamanoDesplazamiento = 1;
        } else {
            out_codigo->bytes[0] = 0xE9;
            // bytes[1..4] quedan en 0x00 reservados para rel32
            out_codigo->longitud = 5;
            out_codigo->tamanoDesplazamiento = 4;
        }
        out_codigo->requiereParcheo = true;
        out_codigo->offsetDesplazamiento = 1;
        return true;
    }

// NUEVO: Formato 10: Saltos condicionales: JE, JNE, JG, JL, JGE, JLE, JZ, JNZ
    uint8_t op_jcc = obtener_opcode_jcc_rel32(inst->mnemonico);
    if (op_jcc != 0x00 &&
        inst->cantidadOperandos == 1 &&
        inst->operandos[0].tipo == OPERANDO_ETIQUETA) {

        if (inst->operandos[0].tamano_bits == 8) {
            out_codigo->bytes[0] = (uint8_t)(op_jcc - 0x10); // 74, 75, 7C, 7D, 7E, 7F
            out_codigo->bytes[1] = 0x00;
            out_codigo->longitud = 2;
            out_codigo->offsetDesplazamiento = 1;
            out_codigo->tamanoDesplazamiento = 1;
        } else {
            out_codigo->bytes[0] = 0x0F;
            out_codigo->bytes[1] = op_jcc;
            // bytes[2..5] quedan en 0x00 reservados para rel32
            out_codigo->longitud = 6;
            out_codigo->offsetDesplazamiento = 2;
            out_codigo->tamanoDesplazamiento = 4;
        }
        out_codigo->requiereParcheo = true;
        return true;
    }

    // Error: Combinación sintáctica no soportada por el codificador actual
    fprintf(stderr, "[ERROR CODIFICACION] Linea %u: Forma de operacion no soportada para mnemónico '%s'\n", 
            inst->numeroLinea, inst->mnemonico);
    return false;
}
