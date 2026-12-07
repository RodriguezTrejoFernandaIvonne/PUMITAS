#ifndef ENCODER_H
#define ENCODER_H

#include <stdbool.h>
#include "estructuras.h"

// Codifica una Instruccion sintácticamente válida a código máquina binario IA-32.
// Retorna true si la codificación tuvo éxito; false si la forma de operación no es soportada.
bool encoder_codificar_instruccion(const Instruccion *inst, CodigoMaquina *out_codigo);

#endif
