# Makefile portable para el Ejemplo 1 (Carga y analisis de imagenes con OpenCV).
#
# El Makefile original del docente se conserva en Makefile.profesor: usa rutas
# absolutas de su equipo (/home/vlarobbyk/...) y no funciona en otras maquinas.
# Este usa pkg-config para encontrar OpenCV.
#
# Uso:
#   make                        compila y genera vision.bin
#   make run                    compila (si hace falta) y ejecuta
#   make clean                  borra vision.bin
#   make OPENCV_PKG=opencv5     fuerza el paquete de pkg-config
#   make CXX=clang++            usa otro compilador
#   make CXXFLAGS="-O2 -Wall -Wextra"   activa avisos del compilador
#
# Funciona igual en Bash, Zsh y Fish porque make ejecuta los comandos con /bin/sh.

CXX      ?= g++
CXXSTD   ?= c++17
CXXFLAGS ?= -O2
TARGET   := vision.bin
SRC      := Principal.cpp

# Paquete de pkg-config: se puede fijar a mano con OPENCV_PKG=...
# Si no se indica, se usa el primero que exista entre opencv4, opencv5 y opencv.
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

.PHONY: all run clean info

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) -std=$(CXXSTD) $(CXXFLAGS) $(SRC) $(OPENCV_CFLAGS) $(OPENCV_LIBS) -o $(TARGET)

# Se ejecuta desde esta carpeta: las rutas de imagenes y dataset son relativas.
run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

# Muestra que detecto el Makefile (util para depurar).
info:
	@echo "Compilador : $(CXX) -std=$(CXXSTD)"
	@echo "Paquete    : $(OPENCV_PKG)"
	@echo "CFLAGS     : $(OPENCV_CFLAGS)"
	@echo "LIBS       : $(OPENCV_LIBS)"
