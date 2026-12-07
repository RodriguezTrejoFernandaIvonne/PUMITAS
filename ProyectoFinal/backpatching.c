#include "backpatching.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void registrar_error(ErrorEnsamblado *error, size_t linea, const char *msg) {
    fprintf(stderr, "[ERROR ENSAMBLADO] Linea %zu: %s\n", linea, msg);
    if (error != NULL && !error->hayError) {
        error->hayError = true;
        error->numeroLinea = linea;
        strncpy(error->mensaje, msg, sizeof(error->mensaje) - 1);
        error->mensaje[sizeof(error->mensaje) - 1] = '\0';
    }
}

/* ==================== BUFER DE CODIGO ==================== */

void buffer_inicializar(BufferCodigo *buf) {
    buf->bytes = NULL;
    buf->longitud = 0;
    buf->capacidad = 0;
}

bool buffer_agregar_bytes(BufferCodigo *buf, const uint8_t *datos, size_t n) {
    if (n == 0) return true;
    if (buf->longitud + n > buf->capacidad) {
        size_t nueva_cap = (buf->capacidad == 0) ? 64 : buf->capacidad * 2;
        while (nueva_cap < buf->longitud + n) {
            nueva_cap *= 2;
        }
        uint8_t *nuevo = (uint8_t *)realloc(buf->bytes, nueva_cap);
        if (!nuevo) return false;
        buf->bytes = nuevo;
        buf->capacidad = nueva_cap;
    }
    memcpy(&buf->bytes[buf->longitud], datos, n);
    buf->longitud += n;
    return true;
}

void buffer_liberar(BufferCodigo *buf) {
    free(buf->bytes);
    buf->bytes = NULL;
    buf->longitud = 0;
    buf->capacidad = 0;
}

bool buffer_guardar_binario(const BufferCodigo *buf, const char *ruta) {
    FILE *f = fopen(ruta, "wb");
    if (!f) {
        fprintf(stderr, "[ERROR IO] No se pudo crear el archivo binario '%s'\n", ruta);
        return false;
    }
    if (buf->longitud > 0) {
        fwrite(buf->bytes, 1, buf->longitud, f);
    }
    fclose(f);
    return true;
}

/* ==================== TABLA DE SIMBOLOS ==================== */

void tabla_inicializar(TablaSimbolos *tabla) {
    tabla->elementos = NULL;
    tabla->cantidad = 0;
    tabla->capacidad = 0;
}

void tabla_liberar(TablaSimbolos *tabla) {
    free(tabla->elementos);
    tabla->elementos = NULL;
    tabla->cantidad = 0;
    tabla->capacidad = 0;
}

Simbolo *tabla_buscar_simbolo(TablaSimbolos *tabla, const char *nombre) {
    for (size_t i = 0; i < tabla->cantidad; i++) {
        if (strcmp(tabla->elementos[i].nombre, nombre) == 0) {
            return &tabla->elementos[i];
        }
    }
    return NULL;
}

bool tabla_registrar_etiqueta(TablaSimbolos *tabla, const char *nombre,
                              uint32_t direccion, size_t numeroLinea,
                              ErrorEnsamblado *error) {
    Simbolo *existente = tabla_buscar_simbolo(tabla, nombre);
    if (existente != NULL) {
        if (existente->definida) {
            char msg[256];
            snprintf(msg, sizeof(msg), "Etiqueta duplicada '%s' (ya definida en 0x%08X)",
                     nombre, existente->direccion);
            registrar_error(error, numeroLinea, msg);
            return false;
        }
        existente->direccion = direccion;
        existente->definida = true;
        return true;
    }

    if (tabla->cantidad >= tabla->capacidad) {
        size_t nueva_cap = (tabla->capacidad == 0) ? 16 : tabla->capacidad * 2;
        Simbolo *nuevo = (Simbolo *)realloc(tabla->elementos, nueva_cap * sizeof(Simbolo));
        if (!nuevo) return false;
        tabla->elementos = nuevo;
        tabla->capacidad = nueva_cap;
    }

    Simbolo *sim = &tabla->elementos[tabla->cantidad++];
    strncpy(sim->nombre, nombre, sizeof(sim->nombre) - 1);
    sim->nombre[sizeof(sim->nombre) - 1] = '\0';
    sim->direccion = direccion;
    sim->definida = true;
    sim->usada = false;
    return true;
}

void tabla_imprimir(const TablaSimbolos *tabla) {
    printf("\n==================== TABLA DE SIMBOLOS ====================\n");
    printf("%-20s | %-10s | %-10s | %-6s\n", "Etiqueta", "Direccion", "Estado", "Usada");
    printf("-----------------------------------------------------------\n");
    if (tabla->cantidad == 0) {
        printf("(Sin etiquetas declaradas)\n");
        return;
    }
    for (size_t i = 0; i < tabla->cantidad; i++) {
        const Simbolo *s = &tabla->elementos[i];
        printf("%-20s | %-10u | %-10s | %-6s\n",
               s->nombre,
               s->direccion,
               s->definida ? "Definida" : "Pendiente",
               s->usada ? "Si" : "No");
    }
}

void tabla_reportar_no_usadas(const TablaSimbolos *tabla) {
    for (size_t i = 0; i < tabla->cantidad; i++) {
        const Simbolo *s = &tabla->elementos[i];
        if (s->definida && !s->usada) {
            printf("[ADVERTENCIA] La etiqueta '%s' (dir %u) fue declarada pero nunca utilizada.\n",
                   s->nombre, s->direccion);
        }
    }
}

/* ==================== REFERENCIAS PENDIENTES ==================== */

void referencias_inicializar(ListaReferencias *lista) {
    lista->elementos = NULL;
    lista->cantidad = 0;
    lista->capacidad = 0;
}

void referencias_liberar(ListaReferencias *lista) {
    free(lista->elementos);
    lista->elementos = NULL;
    lista->cantidad = 0;
    lista->capacidad = 0;
}

bool referencias_agregar(ListaReferencias *lista, const char *nombreEtiqueta,
                         uint32_t posDisp, uint32_t dirSiguiente,
                         uint8_t tamanoDisp, size_t numeroLinea) {
    if (lista->cantidad >= lista->capacidad) {
        size_t nueva_cap = (lista->capacidad == 0) ? 16 : lista->capacidad * 2;
        ReferenciaPendiente *nuevo = (ReferenciaPendiente *)realloc(
            lista->elementos, nueva_cap * sizeof(ReferenciaPendiente));
        if (!nuevo) return false;
        lista->elementos = nuevo;
        lista->capacidad = nueva_cap;
    }

    ReferenciaPendiente *ref = &lista->elementos[lista->cantidad++];
    strncpy(ref->nombreEtiqueta, nombreEtiqueta, sizeof(ref->nombreEtiqueta) - 1);
    ref->nombreEtiqueta[sizeof(ref->nombreEtiqueta) - 1] = '\0';
    ref->posicionDesplazamiento = posDisp;
    ref->direccionSiguienteInstruccion = dirSiguiente;
    ref->tamanoDesplazamiento = tamanoDisp;
    ref->numeroLinea = numeroLinea;
    ref->resuelta = false;
    return true;
}

void referencias_imprimir(const ListaReferencias *lista, const char *titulo) {
    printf("\n============== %s ==============\n", titulo);
    printf("%-16s | %-8s | %-8s | %-6s | %-5s | %-10s\n",
           "Etiqueta", "Pos.Buf", "Dir.Sig", "Bytes", "Linea", "Estado");
    printf("--------------------------------------------------------------------\n");
    if (lista->cantidad == 0) {
        printf("(Sin referencias pendientes)\n");
        return;
    }
    for (size_t i = 0; i < lista->cantidad; i++) {
        const ReferenciaPendiente *r = &lista->elementos[i];
        printf("%-16s | %-8u | %-8u | %-6u | %-5zu | %-10s\n",
               r->nombreEtiqueta,
               r->posicionDesplazamiento,
               r->direccionSiguienteInstruccion,
               r->tamanoDesplazamiento,
               r->numeroLinea,
               r->resuelta ? "Resuelta" : "Pendiente");
    }
}

/* ==================== DESPLAZAMIENTO Y BACKPATCHING ==================== */

bool escribir_desplazamiento_le(BufferCodigo *codigo, uint32_t posDisp,
                                int64_t desplazamiento, uint8_t tamanoDisp,
                                size_t numeroLinea, ErrorEnsamblado *error) {
    if (posDisp + tamanoDisp > codigo->longitud) {
        registrar_error(error, numeroLinea, "Posicion de parcheo fuera del bufer de codigo");
        return false;
    }

    if (tamanoDisp == 1) {
        if (desplazamiento < -128 || desplazamiento > 127) {
            char msg[256];
            snprintf(msg, sizeof(msg),
                     "Desplazamiento (%lld) fuera de rango para rel8 [-128, 127]",
                     (long long)desplazamiento);
            registrar_error(error, numeroLinea, msg);
            return false;
        }
        /* Complemento a dos en 1 byte */
        codigo->bytes[posDisp] = (uint8_t)(int8_t)desplazamiento;
        return true;
    }

    if (tamanoDisp == 4) {
        if (desplazamiento < INT32_MIN || desplazamiento > INT32_MAX) {
            char msg[256];
            snprintf(msg, sizeof(msg),
                     "Desplazamiento (%lld) fuera de rango para rel32",
                     (long long)desplazamiento);
            registrar_error(error, numeroLinea, msg);
            return false;
        }
        /* Complemento a dos en 4 bytes y orden little-endian */
        uint32_t val = (uint32_t)(int32_t)desplazamiento;
        codigo->bytes[posDisp + 0] = (uint8_t)(val & 0xFF);
        codigo->bytes[posDisp + 1] = (uint8_t)((val >> 8) & 0xFF);
        codigo->bytes[posDisp + 2] = (uint8_t)((val >> 16) & 0xFF);
        codigo->bytes[posDisp + 3] = (uint8_t)((val >> 24) & 0xFF);
        return true;
    }

    registrar_error(error, numeroLinea, "Tamano de desplazamiento no soportado");
    return false;
}

bool resolver_referencias(BufferCodigo *codigo,
                          TablaSimbolos *tabla,
                          ListaReferencias *referencias,
                          ErrorEnsamblado *error) {
    bool exito = true;

    for (size_t i = 0; i < referencias->cantidad; i++) {
        ReferenciaPendiente *ref = &referencias->elementos[i];
        if (ref->resuelta) continue;

        Simbolo *sim = tabla_buscar_simbolo(tabla, ref->nombreEtiqueta);
        if (sim == NULL || !sim->definida) {
            char msg[256];
            snprintf(msg, sizeof(msg), "Simbolo no definido '%s'", ref->nombreEtiqueta);
            registrar_error(error, ref->numeroLinea, msg);
            exito = false;
            continue;
        }

        sim->usada = true;

        /* desplazamiento = direccion_destino - direccion_siguiente_instruccion */
        int64_t desplazamiento = (int64_t)sim->direccion - (int64_t)ref->direccionSiguienteInstruccion;

        if (!escribir_desplazamiento_le(codigo,
                                        ref->posicionDesplazamiento,
                                        desplazamiento,
                                        ref->tamanoDesplazamiento,
                                        ref->numeroLinea,
                                        error)) {
            exito = false;
            continue;
        }

        ref->resuelta = true;
    }

    return exito;
}