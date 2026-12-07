CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11
TARGET = ensamblador
SRCS = main.c lector.c lexer.c parser.c codificador.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SRCS) lector.h lexer.h parser.h codificador.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

test: $(TARGET)
	./$(TARGET) prueba_etapa4.asm
	./$(TARGET) prueba_completa.asm
	-./$(TARGET) prueba_errores.asm
	-./$(TARGET) ejemplo.asm

clean:
	rm -f $(TARGET) $(TARGET).exe
