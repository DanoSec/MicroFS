CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -Wvla -Werror
TARGET = microfs
OBJECTS = microfs.o
HEADERS = microfs.h
SOURCES = microfs.c

# Declaro los objetivos que representan acciones y no ficheros
.PHONY: clean run rebuild

# Objetivo por defecto que construye el ejecutable
$(TARGET): $(OBJECTS)
	$(CC) $^ -o $@

$(OBJECTS): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJECTS)

run: $(TARGET)
	./$(TARGET)

# Invoco Make nuevamente tras completar la limpieza
rebuild: clean
	$(MAKE) $(TARGET)
