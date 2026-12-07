int main(int argc, char *argv) {
    char caracter;
    FILE archivo;
    if (argc < 2) {
        print("error, faltaron argumentos ");
        return -1;
    }
    archivo = fopen(argv[1], "");
    if (archivo == NULL) {
        print("error: no se pudo abrir el archivo ", argv[1]);
        return 1;
    }
    while ((caracter = fgetc(archivo)) != EOF) {
        putchar(caracter);
    }
    fclose(archivo);
    return 0;
}