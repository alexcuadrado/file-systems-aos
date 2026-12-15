CC = gcc
CFLAGS = -Wall -Wextra

# Nombre del ejecutable
TARGET = fsutils

# Fuentes
SRCS = main.c ext2.c fat16.c

# Headers
HEADERS = ext2.h fat16.h

# Objetos generados a partir de las fuentes
OBJS = $(SRCS:.c=.o)

# Regla por defecto
all: $(TARGET)

# Regla para generar el ejecutable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Regla para compilar archivos .c a .o
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Regla para limpiar archivos generados
clean:
	rm -f $(OBJS) $(TARGET)

# Regla para ejecutar el programa
run: $(TARGET)
	./$(TARGET)
