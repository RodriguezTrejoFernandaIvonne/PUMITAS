#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "estructuras.h"
#include "lector.h"
#include "lexer.h"
#include "parser.h"
#include "encoder.h"

static void procesar_linea(const Token *tokens, int num_tokens, uint32_t num_linea) {
    Instruccion inst;
    CodigoMaquina hex;

    printf("\n--- Procesando Linea %u ---\n", (unsigned)num_linea);
    fflush(stdout);

    if (!parser_analizar_linea(tokens, num_tokens, num_linea, &inst)) {
        return; // Error sintactico reportado en stderr por el parser
    }

    if (strcmp(inst.mnemonico, "BITS") == 0) {
        printf("[AST] Directiva: BITS %s\n",
               inst.cantidadOperandos > 0 ? inst.operandos[0].valor : "");
        return;
    }

    printf("[AST] Mnemonico: %s | Operandos (%u): ",
           inst.mnemonico, (unsigned)inst.cantidadOperandos);
    for (uint8_t i = 0; i < inst.cantidadOperandos; i++) {
        printf("[%s (Tipo:%d)] ", inst.operandos[i].valor, (int)inst.operandos[i].tipo);
    }
    printf("\n");
    fflush(stdout);

    if (encoder_codificar_instruccion(&inst, &hex)) {
        printf("[HEX] Codigo Maquina (%u bytes): ", (unsigned)hex.longitud);
        for (uint8_t i = 0; i < hex.longitud; i++) {
            printf("%02X", hex.bytes[i]);
            if (i + 1 < hex.longitud) {
                putchar(' ');
            }
        }
        printf("\n");
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <archivo.asm>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *ruta = argv[1];
    ArchivoFuente archivo = {0};

    if (!cargar_archivo_fuente(ruta, &archivo)) {
        fprintf(stderr, "[ERROR] No se pudo cargar el archivo '%s'\n", ruta);
        return EXIT_FAILURE;
    }

    printf("=====================================================\n");
    printf("  PROYECTO PUMITAS - ETAPA 4: PARSER & ENCODER IA-32\n");
    printf("  Archivo: %s\n", ruta);
    printf("=====================================================\n");

    for (size_t i = 0; i < archivo.cantidad; i++) {
        ListaTokens tokens_linea;
        inicializar_lista_tokens(&tokens_linea);

        if (!analizar_linea(&archivo.lineas[i], &tokens_linea)) {
            fprintf(stderr, "[ERROR LEXICO] Linea %zu: fallo al tokenizar la linea\n",
                    archivo.lineas[i].numeroLinea);
            liberar_lista_tokens(&tokens_linea);
            continue;
        }

        if (tokens_linea.cantidad == 0) {
            liberar_lista_tokens(&tokens_linea);
            continue;
        }

        // Filtrar comentarios y fines de linea antes de pasar los tokens al parser
        Token *filtrados = malloc(tokens_linea.cantidad * sizeof(Token));
        if (!filtrados) {
            fprintf(stderr, "[ERROR] Memoria insuficiente al procesar la linea %zu\n",
                    archivo.lineas[i].numeroLinea);
            liberar_lista_tokens(&tokens_linea);
            liberar_archivo_fuente(&archivo);
            return EXIT_FAILURE;
        }

        int num_filtrados = 0;
        for (size_t j = 0; j < tokens_linea.cantidad; j++) {
            TipoToken tipo = tokens_linea.datos[j].tipo;
            if (tipo == TOKEN_COMENTARIO || tipo == TOKEN_FIN_LINEA) {
                continue;
            }
            filtrados[num_filtrados++] = tokens_linea.datos[j];
        }

        if (num_filtrados > 0) {
            procesar_linea(filtrados, num_filtrados,
                           (uint32_t)archivo.lineas[i].numeroLinea);
        }

        free(filtrados);
        liberar_lista_tokens(&tokens_linea);
    }

    liberar_archivo_fuente(&archivo);
    return EXIT_SUCCESS;
}
