#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

void contar_elementos(FILE *archivo, long *lineas, long *palabras, long *bytes) {
    int caracter;
    int dentro_de_palabra = 0;
    *lineas = 0;
    *palabras = 0;
    *bytes = 0;

    while ((caracter = getc(archivo)) != EOF) {
        (*bytes)++;
        if (caracter == '\n') {
            (*lineas)++;
        }
        if (isspace(caracter)) {
            dentro_de_palabra = 0;
        } else if (!dentro_de_palabra) {
            dentro_de_palabra = 1;
            (*palabras)++;
        }
    }
}

int main(int argc, char **argv) {
    FILE *archivo;
    long lineas = 0, palabras = 0, bytes = 0;

    if (argc < 2) {
        contar_elementos(stdin, &lineas, &palabras, &bytes);
        printf("%8ld %ld %ld\n", lineas, palabras, bytes);
        return 0;
    }

    archivo = fopen(argv[1], "r");
    if (!archivo) {
        perror("my_wc");
        return 1;
    }

    contar_elementos(archivo, &lineas, &palabras, &bytes);
    printf("%8ld %ld %ld %s\n", lineas, palabras, bytes, argv[1]);
    fclose(archivo);
    return 0;
}