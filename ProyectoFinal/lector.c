#include "lector.h"
#include <string.h>

int abrir_archivo_fuente(const char *ruta, LectorArchivo *lector) {
    if (ruta == NULL || lector == NULL) {
        return 0;
    }

    lector->archivo = fopen(ruta, "r");
    if (lector->archivo == NULL) {
        perror("Error al abrir el archivo fuente");
        return 0;
    }

    lector->lineaActual = 0;
    return 1;
}

int leer_siguiente_linea(LectorArchivo *lector, LineaFuente *linea) {
    if (lector == NULL || lector->archivo == NULL || linea == NULL) {
        return 0;
    }

    linea->estado_lectura = 0;

    if (fgets(linea->contenido, MAX_LONGITUD_LINEA, lector->archivo) == NULL) {
        return 0;
    }

    lector->lineaActual++;
    linea->numeroLinea = lector->lineaActual;
    linea->contenido[strcspn(linea->contenido, "\r\n")] = '\0';
    linea->estado_lectura = 1;

    return 1;
}

void cerrar_archivo_fuente(LectorArchivo *lector) {
    if (lector != NULL && lector->archivo != NULL) {
        fclose(lector->archivo);
        lector->archivo = NULL;
        lector->lineaActual = 0;
    }
}
