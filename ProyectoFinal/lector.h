#ifndef LECTOR_H
#define LECTOR_H

#include <stdio.h>
#include <stddef.h>

#define MAX_LONGITUD_LINEA 256

/* Estructuras heredadas del diseno para compatibilidad */
#define MAX_ETIQUETA 32
#define MAX_DIRECTIVA 16
#define MAX_MNEMONICO 10
#define MAX_OPERANDOS 64

typedef struct {
    char etiqueta[MAX_ETIQUETA];
    char directiva[MAX_DIRECTIVA];
    char mnemonico[MAX_MNEMONICO];
    char operandos[MAX_OPERANDOS];
    int es_valida;
} LineaEnsamblador;

/* Representa una sola linea leida del archivo */
typedef struct {
    char contenido[MAX_LONGITUD_LINEA];
    size_t numeroLinea;
    int estado_lectura; /* 1 = ok, 0 = EOF o error */
} LineaFuente;

/* Controlador para leer linea por linea */
typedef struct {
    FILE *archivo;
    size_t lineaActual;
} LectorArchivo;

int abrir_archivo_fuente(const char *ruta, LectorArchivo *lector);
int leer_siguiente_linea(LectorArchivo *lector, LineaFuente *linea);
void cerrar_archivo_fuente(LectorArchivo *lector);

#endif
