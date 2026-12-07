#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lector.h"
#include "lexer.h"
#include "parser.h"
#include "codificador.h"

#define MAX_INSTRUCCIONES_SALIDA 512

typedef struct {
    size_t numeroLinea;
    CodigoMaquina codigo;
} RegistroSalida;

static void imprimir_uso(const char *programa) {
    printf("Uso: %s [archivo.asm] [--tokens | --hex]\n", programa);
    printf("  (sin opciones) : muestra analisis sintactico, codificacion y resumen hexadecimal.\n");
    printf("  --tokens       : incluye ademas el volcado completo de tokens por linea.\n");
    printf("  --hex          : imprime unicamente la secuencia hexadecimal generada.\n");
}

int main(int argc, char *argv[]) {
    const char *ruta = "prueba_etapa4.asm";
    bool mostrar_tokens = false;
    bool solo_hex = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) {
            mostrar_tokens = true;
        } else if (strcmp(argv[i], "--hex") == 0) {
            solo_hex = true;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            imprimir_uso(argv[0]);
            return EXIT_SUCCESS;
        } else {
            ruta = argv[i];
        }
    }

    LectorArchivo lector;
    if (!abrir_archivo_fuente(ruta, &lector)) {
        return EXIT_FAILURE;
    }

    DiccionarioC diccionario;
    inicializar_diccionario(&diccionario);

    LineaFuente linea;
    TokensLinea tokens;
    RegistroSalida salida[MAX_INSTRUCCIONES_SALIDA];
    size_t total_salida = 0;

    size_t total_instrucciones = 0;
    size_t total_codificadas = 0;
    size_t total_no_soportadas = 0;
    size_t total_errores_sintacticos = 0;
    size_t total_bytes = 0;

    if (!solo_hex) {
        printf("============================================================\n");
        printf(" ENSAMBLADOR IA-32 (ETAPA 4) - Archivo: %s\n", ruta);
        printf("============================================================\n");
    }

    while (leer_siguiente_linea(&lector, &linea)) {
        int retorno = analizar_linea(&linea, &diccionario, &tokens);

        Instruccion instruccion;
        bool es_instruccion = analizar_instruccion(tokens.tokens, tokens.cantidad, &instruccion);

        if (!solo_hex) {
            printf("Linea %zu: \"%s\"\n", linea.numeroLinea, linea.contenido);
            if (mostrar_tokens) {
                printf("  [Lexer] Estado: %d | Tokens: %zu/%d\n",
                       retorno, tokens.cantidad, MAX_TOKENS_POR_LINEA);
                imprimir_tokens_linea(&tokens);
            }
        }

        if (es_instruccion) {
            total_instrucciones++;
            if (!solo_hex) {
                imprimir_instruccion(&instruccion);
            }

            CodigoMaquina codigo;
            if (codificar_instruccion(&instruccion, &codigo)) {
                total_codificadas++;
                total_bytes += codigo.longitud;

                if (total_salida < MAX_INSTRUCCIONES_SALIDA) {
                    salida[total_salida].numeroLinea = linea.numeroLinea;
                    salida[total_salida].codigo = codigo;
                    total_salida++;
                }

                if (solo_hex) {
                    imprimir_codigo_hexadecimal(&codigo);
                } else {
                    printf("  [Codificador] Forma: %s | Opcode: 0x%02X",
                           obtener_nombre_forma_operacion(codigo.forma),
                           codigo.opcode);
                    if (codigo.usa_modrm) {
                        printf(" | ModR/M: 0x%02X", codigo.modrm);
                    }
                    printf(" | Bytes (%zu): ", codigo.longitud);
                    imprimir_codigo_hexadecimal(&codigo);
                }
            } else {
                total_no_soportadas++;
                if (solo_hex) {
                    fprintf(stderr, "[NO SOPORTADA] Linea %zu: %s\n",
                            linea.numeroLinea, codigo.mensajeError);
                } else {
                    printf("  [Codificador - NO SOPORTADA] %s\n", codigo.mensajeError);
                }
            }
        } else {
            switch (instruccion.tipo_sentencia) {
                case SENTENCIA_VACIA:
                    if (!solo_hex) {
                        printf("  [Parser] Linea vacia o comentario (sin codigo maquina)\n");
                    }
                    break;

                case SENTENCIA_DIRECTIVA:
                    if (!solo_hex) {
                        printf("  [Parser] Directiva reconocida: %s %s\n",
                               instruccion.directiva, instruccion.argumento_directiva);
                    }
                    break;

                case SENTENCIA_ETIQUETA:
                    if (!solo_hex) {
                        printf("  [Parser] Etiqueta reconocida: %s\n", instruccion.etiqueta);
                    }
                    break;

                case SENTENCIA_ERROR_SINTACTICO:
                    total_errores_sintacticos++;
                    if (solo_hex) {
                        fprintf(stderr, "[ERROR SINTACTICO] Linea %zu, Col %zu: %s\n",
                                instruccion.numeroLinea, instruccion.columnaError,
                                instruccion.mensajeError);
                    } else {
                        printf("  [Parser - ERROR SINTACTICO] Col %zu: %s\n",
                               instruccion.columnaError, instruccion.mensajeError);
                    }
                    break;

                default:
                    break;
            }
        }

        liberar_tokens_linea(&tokens);
        if (!solo_hex) {
            printf("------------------------------------------------------------\n");
        }
    }

    cerrar_archivo_fuente(&lector);

    if (!solo_hex) {
        printf("\n=== SECUENCIA HEXADECIMAL GENERADA ===\n");
        if (total_salida == 0) {
            printf("(No se genero codigo maquina)\n");
        } else {
            for (size_t i = 0; i < total_salida; i++) {
                imprimir_codigo_hexadecimal(&salida[i].codigo);
            }
        }

        printf("\n=== RESUMEN DE EJECUCION ===\n");
        printf("  Instrucciones reconocidas : %zu\n", total_instrucciones);
        printf("  Instrucciones codificadas : %zu\n", total_codificadas);
        printf("  No soportadas (Etapa 4)   : %zu\n", total_no_soportadas);
        printf("  Errores sintacticos       : %zu\n", total_errores_sintacticos);
        printf("  Total de bytes generados  : %zu\n", total_bytes);
    }

    return (total_errores_sintacticos > 0) ? EXIT_FAILURE : EXIT_SUCCESS;
}
