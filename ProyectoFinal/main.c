#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lector.h"
#include "lexer.h"
#include "estructuras.h"
#include "parser.h"
#include "encoder.h"

/* Punto de entrada principal: integra lectura, analisis lexico, sintactico y codificacion */
int main(int argc, char *argv[]) {
    const char *ruta = (argc > 1) ? argv[1] : "prueba_etapa4.asm";
    LectorArchivo lector;
    DiccionarioC dic;

    /* Inicializar catalogo de mnemonicos, registros y directivas */
    inicializar_diccionario(&dic);

    if (!abrir_archivo_fuente(ruta, &lector)) {
        return EXIT_FAILURE;
    }

    LineaFuente linea;
    TokensLinea tokens_linea;
    Instruccion inst;
    CodigoMaquina hex;

    printf("=========================================================\n");
    printf("   PROYECTO PUMITAS - ETAPA 4: PARSER & ENCODER IA-32   \n");
    printf("=========================================================\n");

    /* Procesar el archivo fuente linea por linea */
    while (leer_siguiente_linea(&lector, &linea)) {
        if (analizar_linea(&linea, &dic, &tokens_linea)) {
            // Omitir lineas vacias o que unicamente contienen comentarios
            if (tokens_linea.cantidad == 0 ||
                tokens_linea.tokens[0].tipo == TOKEN_FIN_LINEA ||
                tokens_linea.tokens[0].tipo == TOKEN_COMENTARIO) {
                liberar_tokens_linea(&tokens_linea);
                continue;
            }

            printf("\n--- Procesando Linea %zu: %s ---\n", linea.numeroLinea, linea.contenido);
            fflush(stdout);
            /* Fase 3: Analisis sintactico y construccion de la instruccion */
            if (parser_analizar_linea(tokens_linea.tokens, (int)tokens_linea.cantidad, (uint32_t)linea.numeroLinea, &inst)) {
                if (strcmp(inst.mnemonico, "BITS") == 0) {
                    printf("[AST] Directiva: BITS %s\n", inst.operandos[0].valor);
                } else {
                    // Imprimir arbol de sintaxis abstracta simplificado
                    printf("[AST] Mnemonico: %s | Operandos (%u): ", inst.mnemonico, inst.cantidadOperandos);
                    for (int i = 0; i < inst.cantidadOperandos; i++) {
                        printf("[%s (Tipo:%d)] ", inst.operandos[i].valor, inst.operandos[i].tipo);
                    }
                    printf("\n");

                    /* Fase 4: Codificacion a codigo maquina hexadecimal IA-32 */
                    if (encoder_codificar_instruccion(&inst, &hex)) {
                        printf("[HEX] Codigo Maquina (%u bytes): ", hex.longitud);
                        for (int i = 0; i < hex.longitud; i++) {
                            printf("%02X ", hex.bytes[i]);
                        }
                        printf("\n");
                    }
                }
            }

            // Liberar memoria dinamica de los lexemas de la linea actual
            liberar_tokens_linea(&tokens_linea);
        }
    }

    cerrar_archivo_fuente(&lector);
    return EXIT_SUCCESS;
}
