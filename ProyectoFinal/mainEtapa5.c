#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lector.h"
#include "lexer.h"
#include "estructuras.h"
#include "parser.h"
#include "encoder.h"
#include "backpatching.h"

int main(int argc, char *argv[]) {
    const char *ruta_entrada = (argc > 1) ? argv[1] : "prueba_etapa5.asm";
    const char *ruta_salida  = (argc > 2) ? argv[2] : "salida.bin";

    LectorArchivo lector;
    DiccionarioC dic;
    BufferCodigo buffer;
    TablaSimbolos tabla;
    ListaReferencias referencias;
    ErrorEnsamblado error = {false, 0, ""};
    bool hubo_errores = false;

    inicializar_diccionario(&dic);
    buffer_inicializar(&buffer);
    tabla_inicializar(&tabla);
    referencias_inicializar(&referencias);

    if (!abrir_archivo_fuente(ruta_entrada, &lector)) {
        return EXIT_FAILURE;
    }

    LineaFuente linea;
    TokensLinea tokens_linea;
    Instruccion inst;
    CodigoMaquina hex;

    printf("===============================================================\n");
    printf("   PROYECTO PUMITAS - ETAPA 5: BACKPATCHING & CODIGO MAQUINA   \n");
    printf("===============================================================\n");
    printf("Archivo fuente: %s\n", ruta_entrada);

    /* ==================== FASE 1: ANALISIS Y BUFER ==================== */
    while (leer_siguiente_linea(&lector, &linea)) {
        if (!analizar_linea(&linea, &dic, &tokens_linea)) {
            continue;
        }

        if (tokens_linea.cantidad == 0 ||
            tokens_linea.tokens[0].tipo == TOKEN_FIN_LINEA ||
            tokens_linea.tokens[0].tipo == TOKEN_COMENTARIO) {
            liberar_tokens_linea(&tokens_linea);
            continue;
        }

        printf("\n[Linea %zu | Dir 0x%04zX] %s\n", linea.numeroLinea, buffer.longitud, linea.contenido);

        if (!parser_analizar_linea(tokens_linea.tokens, (int)tokens_linea.cantidad,
                                   (uint32_t)linea.numeroLinea, &inst)) {
            hubo_errores = true;
            liberar_tokens_linea(&tokens_linea);
            continue;
        }

        // 1. Si hay declaracion de etiqueta, registrarla con la direccion actual
        if (inst.tieneEtiqueta) {
            if (tabla_registrar_etiqueta(&tabla, inst.etiqueta,
                                         (uint32_t)buffer.longitud,
                                         linea.numeroLinea, &error)) {
                printf("  -> [ETIQUETA] '%s' registrada en direccion %zu\n",
                       inst.etiqueta, buffer.longitud);
            } else {
                hubo_errores = true;
            }
        }

        // 2. Si hay instruccion, codificarla y agregarla al bufer
        if (inst.mnemonico[0] != '\0') {
            if (strcmp(inst.mnemonico, "BITS") == 0) {
                printf("  -> [DIRECTIVA] BITS %s\n", inst.operandos[0].valor);
            } else if (encoder_codificar_instruccion(&inst, &hex)) {
                uint32_t dirInicio    = (uint32_t)buffer.longitud;
                uint32_t dirSiguiente = dirInicio + hex.longitud;
                uint32_t posDisp      = dirInicio + hex.offsetDesplazamiento;

                if (!buffer_agregar_bytes(&buffer, hex.bytes, hex.longitud)) {
                    fprintf(stderr, "[ERROR MEMORIA] No se pudo expandir el bufer de codigo\n");
                    hubo_errores = true;
                } else if (hex.requiereParcheo) {
                    const char *destino = inst.operandos[0].valor;
                    Simbolo *sim = tabla_buscar_simbolo(&tabla, destino);

                    if (sim != NULL && sim->definida) {
                        // Salto hacia atras: etiqueta ya definida, resolver de inmediato
                        sim->usada = true;
                        int64_t disp = (int64_t)sim->direccion - (int64_t)dirSiguiente;
                        if (escribir_desplazamiento_le(&buffer, posDisp, disp,
                                                       hex.tamanoDesplazamiento,
                                                       inst.numeroLinea, &error)) {
                            printf("  -> [SALTO ATRAS] %s '%s' (disp=%lld) -> ",
                                   inst.mnemonico, destino, (long long)disp);
                            for (uint8_t i = 0; i < hex.longitud; i++) {
                                printf("%02X ", buffer.bytes[dirInicio + i]);
                            }
                            printf("\n");
                        } else {
                            hubo_errores = true;
                        }
                    } else {
                        // Salto hacia adelante: dejar 0x00 y registrar referencia pendiente
                        referencias_agregar(&referencias, destino, posDisp, dirSiguiente,
                                            hex.tamanoDesplazamiento, inst.numeroLinea);
                        printf("  -> [PENDIENTE] %s '%s' (pos=%u, dirSig=%u) -> ",
                               inst.mnemonico, destino, posDisp, dirSiguiente);
                        for (uint8_t i = 0; i < hex.longitud; i++) {
                            printf("%02X ", buffer.bytes[dirInicio + i]);
                        }
                        printf("\n");
                    }
                } else {
                    printf("  -> [HEX] ");
                    for (uint8_t i = 0; i < hex.longitud; i++) {
                        printf("%02X ", hex.bytes[i]);
                    }
                    printf("(%u bytes)\n", hex.longitud);
                }
            } else {
                hubo_errores = true;
            }
        }

        liberar_tokens_linea(&tokens_linea);
    }

    cerrar_archivo_fuente(&lector);

    /* ==================== FASE 2: BACKPATCHING ==================== */
    referencias_imprimir(&referencias, "REFERENCIAS PENDIENTES (ANTES DEL BACKPATCHING)");

    printf("\n>>> Ejecutando Backpatching...\n");
    if (!resolver_referencias(&buffer, &tabla, &referencias, &error)) {
        hubo_errores = true;
    }

    tabla_imprimir(&tabla);
    referencias_imprimir(&referencias, "REFERENCIAS (DESPUES DEL BACKPATCHING)");

    printf("\n");
    tabla_reportar_no_usadas(&tabla);

    if (hubo_errores) {
        fprintf(stderr, "\n[FALLO] Se detectaron errores durante el ensamblado. No se genero '%s'.\n",
                ruta_salida);
        buffer_liberar(&buffer);
        tabla_liberar(&tabla);
        referencias_liberar(&referencias);
        return EXIT_FAILURE;
    }

    printf("\n================= CODIGO MAQUINA FINAL (%zu bytes) =================\n", buffer.longitud);
    for (size_t i = 0; i < buffer.longitud; i++) {
        printf("%02X ", buffer.bytes[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    if (buffer.longitud % 16 != 0) printf("\n");

    if (buffer_guardar_binario(&buffer, ruta_salida)) {
        printf("\n[OK] Archivo binario generado correctamente: %s\n", ruta_salida);
    }

    buffer_liberar(&buffer);
    tabla_liberar(&tabla);
    referencias_liberar(&referencias);
    return EXIT_SUCCESS;
}