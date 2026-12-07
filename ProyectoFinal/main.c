#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "estructuras.h"
#include "parser.h"
#include "encoder.h"

// Función auxiliar de prueba para simular la entrada proveniente de los Módulos 1 y 2
void procesar_linea_prueba(Token *tokens, int num_tokens, uint32_t num_linea) {
    Instruccion inst;
    CodigoMaquina hex;

    printf("\n--- Procesando Linea %u ---\n", num_linea);

    if (!parser_analizar_linea(tokens, num_tokens, num_linea, &inst)) {
        return; // Error sintáctico reportado en stderr
    }

    if (strcmp(inst.mnemonico, "BITS") == 0) {
        printf("[AST] Directiva: BITS %s\n", inst.operandos[0].valor);
        return;
    }

    // Imprimir Árbol de Sintaxis Abstracta Simplificado
    printf("[AST] Mnemonico: %s | Operandos (%u): ", inst.mnemonico, inst.cantidadOperandos);
    for (int i = 0; i < inst.cantidadOperandos; i++) {
        printf("[%s (Tipo:%d)] ", inst.operandos[i].valor, inst.operandos[i].tipo);
    }
    printf("\n");

    // Intentar codificación a binario IA-32
    if (encoder_codificar_instruccion(&inst, &hex)) {
        printf("[HEX] Codigo Maquina (%u bytes): ", hex.longitud);
        for (int i = 0; i < hex.longitud; i++) {
            printf("%02X ", hex.bytes[i]);
        }
        printf("\n");
    }
}

int main() {
    printf("=========================================================\n");
    printf("   PROYECTO PUMITAS - ETAPA 4: PARSER & ENCODER IA-32   \n");
    printf("=========================================================\n");

    // Caso 1: BITS 32
    Token l1[] = {{TOKEN_DIRECTIVA, "BITS"}, {TOKEN_NUMERO, "32"}};
    procesar_linea_prueba(l1, 2, 1);

    // Caso 2: MOV EAX, 10
    Token l2[] = {{TOKEN_INSTRUCCION, "MOV"}, {TOKEN_PALABRA_RESERVADA, "EAX"}, {TOKEN_SEPARADOR, ","}, {TOKEN_NUMERO, "10"}};
    procesar_linea_prueba(l2, 4, 2);

    // Caso 3: MOV EBX, 20
    Token l3[] = {{TOKEN_INSTRUCCION, "MOV"}, {TOKEN_PALABRA_RESERVADA, "EBX"}, {TOKEN_SEPARADOR, ","}, {TOKEN_NUMERO, "20"}};
    procesar_linea_prueba(l3, 4, 3);

    // Caso 4: ADD EAX, EBX
    Token l4[] = {{TOKEN_INSTRUCCION, "ADD"}, {TOKEN_PALABRA_RESERVADA, "EAX"}, {TOKEN_SEPARADOR, ","}, {TOKEN_PALABRA_RESERVADA, "EBX"}};
    procesar_linea_prueba(l4, 4, 4);

    // Caso 5: SUB EAX, EBX
    Token l5[] = {{TOKEN_INSTRUCCION, "SUB"}, {TOKEN_PALABRA_RESERVADA, "EAX"}, {TOKEN_SEPARADOR, ","}, {TOKEN_PALABRA_RESERVADA, "EBX"}};
    procesar_linea_prueba(l5, 4, 5);

    // Caso 6: MOV ECX, EDX
    Token l6[] = {{TOKEN_INSTRUCCION, "MOV"}, {TOKEN_PALABRA_RESERVADA, "ECX"}, {TOKEN_SEPARADOR, ","}, {TOKEN_PALABRA_RESERVADA, "EDX"}};
    procesar_linea_prueba(l6, 4, 6);

    // PRUEBAS DE ERRORES SINTÁCTICOS Y DE CODIFICACIÓN
    printf("\n=== EJECUCION DE CASOS DE PRUEBA DE ERROR ===");

    // Error Sintáctico: Coma faltante (MOV EAX EBX)
    Token l7[] = {{TOKEN_INSTRUCCION, "MOV"}, {TOKEN_PALABRA_RESERVADA, "EAX"}, {TOKEN_PALABRA_RESERVADA, "EBX"}};
    procesar_linea_prueba(l7, 3, 7);

    // Error Sintáctico: Token basura al final (ADD EAX, EBX 99)
    Token l8[] = {{TOKEN_INSTRUCCION, "ADD"}, {TOKEN_PALABRA_RESERVADA, "EAX"}, {TOKEN_SEPARADOR, ","}, {TOKEN_PALABRA_RESERVADA, "EBX"}, {TOKEN_NUMERO, "99"}};
    procesar_linea_prueba(l8, 5, 8);

    // Error de Codificación: Forma de operación no soportada (MOV EAX, [EBX+4])
    Token l9[] = {{TOKEN_INSTRUCCION, "MOV"}, {TOKEN_PALABRA_RESERVADA, "EAX"}, {TOKEN_SEPARADOR, ","}, {TOKEN_PALABRA_RESERVADA, "[EBX+4]"}};
    procesar_linea_prueba(l9, 4, 9);

    return 0;
}
