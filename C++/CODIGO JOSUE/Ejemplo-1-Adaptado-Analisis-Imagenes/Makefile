# Makefile del Ejemplo 1 adaptado (analisis de imagenes con OpenCV).
# Misma deteccion de OpenCV por pkg-config que el Ejemplo 1 del docente.
#
#   make                       compila y genera analisis.bin
#   make run                   ejecuta con los valores por defecto
#   make run ARGS="--ayuda"    ejecuta pasando argumentos
#   make OPENCV_PKG=opencv5    fuerza el paquete de pkg-config
#   make clean                 borra analisis.bin
#
# Funciona igual en Bash, Zsh y Fish porque make ejecuta los comandos con /bin/sh.

CXX      ?= g++
CXXSTD   ?= c++17
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
TARGET   := analisis.bin
SRC      := Principal.cpp
ARGS     ?=

OPENCV_PKG ?= $(firstword $(foreach p,opencv4 opencv5 opencv,$(shell pkg-config --exists $(p) 2>/dev/null && echo $(p))))

ifneq ($(MAKECMDGOALS),clean)
ifeq ($(strip $(OPENCV_PKG)),)
$(error No se encontro OpenCV con pkg-config (probados: opencv4, opencv5, opencv). \
Instalalo (Arch/CachyOS: sudo pacman -S opencv) o indica el paquete: make OPENCV_PKG=<nombre>)
endif
ifneq ($(shell pkg-config --exists $(OPENCV_PKG) 2>/dev/null && echo ok),ok)
$(error pkg-config no conoce el paquete '$(OPENCV_PKG)'. Lista los disponibles con: pkg-config --list-all | grep -i opencv)
endif
endif

OPENCV_CFLAGS := $(shell pkg-config --cflags $(OPENCV_PKG) 2>/dev/null)
OPENCV_LIBS   := $(shell pkg-config --libs $(OPENCV_PKG) 2>/dev/null)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) -std=$(CXXSTD) $(CXXFLAGS) $(SRC) $(OPENCV_CFLAGS) $(OPENCV_LIBS) -o $(TARGET)

# Se ejecuta desde esta carpeta: las rutas por defecto son relativas a ella.
run: $(TARGET)
	./$(TARGET) $(ARGS)

clean:
	rm -f $(TARGET)
