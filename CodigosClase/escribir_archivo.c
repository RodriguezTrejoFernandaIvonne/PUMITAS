#include <stdio.h>

int main(int argc, char *argv) {
    char *nombre = "Mi Nombre";
    FILE archivo;
    if (argc < 2) {
        printf("Error fatal, faltan argumentos");
        return -1;
    }
    archivo = fopen(argv[1], "w");
    if (archivo == NULL) {
        printf("Error: no se pudo abrir el archivo %s", argv[1]);
        return 1;
    }
    for (int i = 0; i < 8; i++) {
        putc(nombre[i], archivo);
    }
    fclose(archivo);
    return 0;
}