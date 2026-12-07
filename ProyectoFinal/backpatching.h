#ifndef BACKPATCHING_H
#define BACKPATCHING_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* Entrada de la Tabla de Simbolos (Seccion 3 del PDF) */
typedef struct {
    char nombre[64];
    uint32_t direccion;
    bool definida;
    bool usada;
} Simbolo;

/* Coleccion dinamica para la Tabla de Simbolos */
typedef struct {
    Simbolo *elementos;
    size_t cantidad;
    size_t capacidad;
} TablaSimbolos;

/* Entrada de la Tabla de Referencias Pendientes (Seccion 4 del PDF) */
typedef struct {
    char nombreEtiqueta[64];
    uint32_t posicionDesplazamiento;
    uint32_t direccionSiguienteInstruccion;
    uint8_t tamanoDesplazamiento;
    size_t numeroLinea;
    bool resuelta;
} ReferenciaPendiente;

/* Coleccion dinamica para Referencias Pendientes (Tabla de referencias cruzadas) */
typedef struct {
    ReferenciaPendiente *elementos;
    size_t cantidad;
    size_t capacidad;
} ListaReferencias;

/* Bufer dinamico del codigo maquina completo del programa */
typedef struct {
    uint8_t *bytes;
    size_t longitud;
    size_t capacidad;
} BufferCodigo;

/* Estructura de reporte de errores de ensamblado / backpatching */
typedef struct {
    bool hayError;
    size_t numeroLinea;
    char mensaje[256];
} ErrorEnsamblado;

/* --- Gestion del bufer de codigo maquina --- */
void buffer_inicializar(BufferCodigo *buf);
bool buffer_agregar_bytes(BufferCodigo *buf, const uint8_t *datos, size_t n);
void buffer_liberar(BufferCodigo *buf);
bool buffer_guardar_binario(const BufferCodigo *buf, const char *ruta);

/* --- Gestion de la Tabla de Simbolos --- */
void tabla_inicializar(TablaSimbolos *tabla);
void tabla_liberar(TablaSimbolos *tabla);
Simbolo *tabla_buscar_simbolo(TablaSimbolos *tabla, const char *nombre);
bool tabla_registrar_etiqueta(TablaSimbolos *tabla, const char *nombre,
                              uint32_t direccion, size_t numeroLinea,
                              ErrorEnsamblado *error);
void tabla_imprimir(const TablaSimbolos *tabla);
void tabla_reportar_no_usadas(const TablaSimbolos *tabla);

/* --- Gestion de Referencias Pendientes --- */
void referencias_inicializar(ListaReferencias *lista);
void referencias_liberar(ListaReferencias *lista);
bool referencias_agregar(ListaReferencias *lista, const char *nombreEtiqueta,
                         uint32_t posDisp, uint32_t dirSiguiente,
                         uint8_t tamanoDisp, size_t numeroLinea);
void referencias_imprimir(const ListaReferencias *lista, const char *titulo);

/* --- Calculo de desplazamientos y Backpatching --- */
bool escribir_desplazamiento_le(BufferCodigo *codigo, uint32_t posDisp,
                                int64_t desplazamiento, uint8_t tamanoDisp,
                                size_t numeroLinea, ErrorEnsamblado *error);

bool resolver_referencias(BufferCodigo *codigo,
                          TablaSimbolos *tabla,
                          ListaReferencias *referencias,
                          ErrorEnsamblado *error);

#endif