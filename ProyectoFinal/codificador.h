#ifndef CODIFICADOR_H
#define CODIFICADOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "parser.h"

typedef enum {
    FORMA_NO_SOPORTADA = 0,
    FORMA_MOV_REG32_IMM32,   // MOV reg32, imm32  -> (0xB8 + reg) + imm32 little-endian
    FORMA_MOV_REG32_REG32,   // MOV reg32, reg32  -> 0x89 + ModR/M(11, src, dst)
    FORMA_ADD_REG32_REG32,   // ADD reg32, reg32  -> 0x01 + ModR/M(11, src, dst)
    FORMA_SUB_REG32_REG32    // SUB reg32, reg32  -> 0x29 + ModR/M(11, src, dst)
} FormaOperacion;

typedef struct {
    uint8_t bytes[16];
    size_t longitud;

    // Informacion estructural de la codificacion
    FormaOperacion forma;
    uint8_t opcode;
    bool usa_modrm;
    uint8_t modrm;
    char mensajeError[MAX_MENSAJE_ERROR];
} CodigoMaquina;

bool codificar_instruccion(
    const Instruccion *instruccion,
    CodigoMaquina *codigo
);

void imprimir_codigo_hexadecimal(
    const CodigoMaquina *codigo
);

int obtener_codigo_registro32(const char *registro);
uint8_t calcular_modrm(uint8_t mod, uint8_t reg, uint8_t rm);
FormaOperacion clasificar_forma_operacion(
    const Instruccion *instruccion,
    char *razon_error,
    size_t tam_error
);
const char *obtener_nombre_forma_operacion(FormaOperacion forma);

#endif
