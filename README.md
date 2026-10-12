# C-plus-plus-es-clave

A ver cómo me va aprendiendo el famoso C++ en 1 mes.

Este repositorio son mis apuntes y código de la materia **Visión por Computador**. C++ es el lenguaje de trabajo de la materia, así que aquí se mezclan dos cosas que avanzan en paralelo:

1. **C++**: aprenderlo desde la estructura básica de un proyecto hasta memoria y punteros.
2. **Visión por Computador**: la teoría de cada unidad y su aplicación con **OpenCV**.

## ¿De qué trata la materia?

La Visión por Computador busca que una máquina **interprete imágenes y video**: desde cómo se forma una imagen en una cámara hasta reconocer objetos o patrones. Se estudia en cuatro unidades:

| Unidad | Tema | Estado |
|---|---|---|
| [Unidad 1](UNIDAD%201%20-%20Formación%20y%20adquisición%20de%20imágenes/unidad1.md) | Formación y adquisición de imágenes | En curso |
| [Unidad 2](UNIDAD%202%20-%20Operaciones%20y%20preprocesamiento%20de%20imágenes/unidad2.md) | Operaciones y preprocesamiento de imágenes | Pendiente |
| [Unidad 3](UNIDAD%203%20-%20Extracción%20de%20características/unidad3.md) | Extracción de características | Pendiente |
| [Unidad 4](UNIDAD%204%20-%20Fundamentos%20de%20descriptores%20avanzados%20y%20reconocimiento%20de%20patrones/unidad4.md) | Fundamentos de descriptores avanzados y reconocimiento de patrones | Pendiente |

## Estructura del repositorio

```text
C-plus-plus-es-clave/
├── README.md                      ← este archivo
├── Conceptos/                     ← notas teóricas
│   ├── 1.-Concepto.md             ← los #include y los headers de C++
│   └── 2.-OpenCV.md               ← qué es OpenCV, cv::Mat, instalación y compilación
├── C++/
│   ├── info.md                    ← resumen del Ejemplo-0 (estructura de un proyecto)
│   ├── CODIGO VLADIMIR/           ← ejemplos que da el profesor
│   │   ├── Ejemplo-0-Estructura-Básica-Proyecto-C++/
│   │   └── Ejemplo-1-Carga-Análisis-Imágenes-OpenCV/
│   └── CODIGO JOSUE/              ← mis propios ejercicios
│       └── C-plus-plus-es-clave/CodigoPiramide/
├── UNIDAD 1 - .../unidad1.md      ← apuntes por unidad
├── UNIDAD 2 - .../unidad2.md
├── UNIDAD 3 - .../unidad3.md
└── UNIDAD 4 - .../unidad4.md
```

## El código

| Proyecto | Qué hace | Qué se aprende |
|---|---|---|
| **Ejemplo-0** (profesor) | Clase `Utilidades` que imprime la serie de Fibonacci | Separar un programa en `.hpp`, `.cpp` y `Principal.cpp`, y compilar con `Makefile`. Resumen en [C++/info.md](C++/info.md) |
| **Ejemplo-1** (profesor) | Carga y muestra una imagen con OpenCV, y recorre un dataset de animales guardando ancho, alto y canales en `data.csv` | `cv::Mat`, `imread`, `resize`, `imshow`, `waitKey`, `std::filesystem`, punteros y memoria dinámica. Explicado en [Conceptos/2.-OpenCV.md](Conceptos/2.-OpenCV.md) |
| **CodigoPiramide** (propio) | Imprime la pirámide `1 x 8 + 1 = 9` … `123456789 x 8 + 9 = 987654321` sin `if`, `while` ni `for` | Recursión, operador ternario, valores por defecto, clases en varios archivos. Lógica en [piramide.md](C++/CODIGO%20JOSUE/C-plus-plus-es-clave/CodigoPiramide/piramide.md) |

## Cómo compilar y ejecutar

Los ejemplos del Ejemplo-0 y de CodigoPiramide solo necesitan `g++` y `make`:

```bash
cd "ruta/del/proyecto"
make        # compila y genera vision.bin
make run    # ejecuta
```

El **Ejemplo-1** necesita OpenCV. El `Makefile` original del profesor tiene rutas de su equipo, así que se compila con `pkg-config`:

```bash
sudo pacman -S opencv          # CachyOS / Arch
g++ -std=c++17 Principal.cpp $(pkg-config --cflags --libs opencv5) -o vision.bin
./vision.bin                   # ejecutar desde la carpeta del ejemplo
```

Los detalles y los errores típicos están en [Conceptos/2.-OpenCV.md](Conceptos/2.-OpenCV.md).

## Entorno

- Sistema operativo: CachyOS (basado en Arch Linux)
- Compilador: GCC / `g++`
- Librería: OpenCV 5.0
- Editor: VS Code

## Por dónde leer

1. [Conceptos/1.-Concepto.md](Conceptos/1.-Concepto.md): qué es un `#include` y qué headers conviene conocer.
2. [C++/info.md](C++/info.md): cómo se organiza un proyecto en C++.
3. [Unidad 1](UNIDAD%201%20-%20Formación%20y%20adquisición%20de%20imágenes/unidad1.md): la teoría de cómo se forma una imagen.
4. [Conceptos/2.-OpenCV.md](Conceptos/2.-OpenCV.md): cómo se representa esa imagen en código con OpenCV.
