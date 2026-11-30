#include <stdio.h>
#include <stdlib.h>
#include "lector.h"
#include "lexer.h"

int main(int argc, char *argv[]) {
    const char *ruta = (argc > 1) ? argv[1] : "ejemplo.asm";

    LectorArchivo lector;
    if (!abrir_archivo_fuente(ruta, &lector)) {
        return EXIT_FAILURE;
    }

    DiccionarioC diccionario;
    inicializar_diccionario(&diccionario);

    LineaFuente linea;
    TokensLinea tokens;

    while (leer_siguiente_linea(&lector, &linea)) {
        printf("Linea %zu: \"%s\"\n", linea.numeroLinea, linea.contenido);
        int retorno = analizar_linea(&linea, &diccionario, &tokens);
        printf("  Estado linea: %d | Total tokens: %zu/%d\n",
               retorno, tokens.cantidad, MAX_TOKENS_POR_LINEA);

        imprimir_tokens_linea(&tokens);
        liberar_tokens_linea(&tokens);
        printf("--------------------------------------------------\n");
    }

    cerrar_archivo_fuente(&lector);
    return EXIT_SUCCESS;
}
