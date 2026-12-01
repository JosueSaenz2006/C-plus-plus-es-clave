# C-plus-plus-es-clave

A ver cómo me va aprendiendo el famoso C++ en 1 mes.

Este repositorio son mis apuntes y código de la materia **Visión por Computador** (Universidad Politécnica Salesiana, docente Vladimir Robles). C++ es el lenguaje de trabajo de la materia, así que aquí avanzan en paralelo dos cosas:

1. **C++**: desde la estructura básica de un proyecto hasta memoria y punteros.
2. **Visión por Computador**: la teoría de cada unidad y su aplicación con **OpenCV**.

## ¿De qué trata la materia?

La Visión por Computador busca que una máquina **interprete imágenes y video**: desde cómo se forma una imagen en una cámara hasta reconocer objetos o patrones. Se estudia en cuatro unidades:

| Unidad | Tema | Estado |
|---|---|---|
| [Unidad 1](UNIDADES/UNIDAD%201%20-%20Formación%20y%20adquisición%20de%20imágenes/unidad1.md) | Formación y adquisición de imágenes | Vista; evaluación práctica U1–U2 rendida |
| [Unidad 2](UNIDADES/UNIDAD%202%20-%20Operaciones%20y%20preprocesamiento%20de%20imágenes/unidad2.md) | Operaciones y preprocesamiento de imágenes | Vista; evaluación práctica U1–U2 rendida |
| [Unidad 3](UNIDADES/UNIDAD%203%20-%20Extracción%20de%20características/unidad3.md) | Extracción de características | En curso |
| [Unidad 4](UNIDADES/UNIDAD%204%20-%20Fundamentos%20de%20descriptores%20avanzados%20y%20reconocimiento%20de%20patrones/unidad4.md) | Fundamentos de descriptores avanzados y reconocimiento de patrones | En curso |

Las cuatro unidades están en [UNIDADES/](UNIDADES/README.md). El proyecto integrador de la Parte I está en `INTERCICLO/`, y el proyecto final del segundo interciclo irá en [FINAL/](FINAL/README.md).

Cómo se relacionan la teoría, los apuntes, los ejemplos y el tutorial del docente: [docs/CONTEXTO_ACADEMICO.md](docs/CONTEXTO_ACADEMICO.md).

## Inicio rápido

```bash
git clone https://github.com/JosueSaenz2006/C-plus-plus-es-clave.git
cd C-plus-plus-es-clave
sudo pacman -S --needed base-devel opencv      # CachyOS / Arch; solo si falta algo

cd "C++/CODIGO VLADIMIR/Ejemplo-0-Estructura-Básica-Proyecto-C++"
make && make run                                # imprime la serie de Fibonacci
```

`make` funciona igual en Bash, Zsh y Fish. Las diferencias entre shells (por ejemplo, al compilar a mano Fish necesita `string split` para las banderas de `pkg-config`), el nombre del paquete de OpenCV (`opencv4` u `opencv5`) y la tabla de errores frecuentes están en la **[guía del entorno](docs/GUIA_ENTORNO.md)**.

## Estructura del repositorio

```text
C-plus-plus-es-clave/
├── README.md                      ← este archivo
├── .gitignore                     ← ejecutables, objetos, temporales, salida/
├── docs/
│   ├── CONTEXTO_ACADEMICO.md      ← fuentes, procedencia del contenido y pendientes
│   └── GUIA_ENTORNO.md            ← clonar, compilar, errores, nuevos ejercicios, GPU
├── Conceptos/                     ← notas teóricas
│   ├── 1.-Concepto.md             ← los #include y los headers de C++
│   └── 2.-OpenCV.md               ← qué es OpenCV, cv::Mat, instalación y compilación
├── C++/
│   ├── info.md                    ← resumen del Ejemplo-0 (estructura de un proyecto)
│   ├── CODIGO VLADIMIR/           ← material del profesor (se conserva el original)
│   │   ├── Ejemplo-0-Estructura-Básica-Proyecto-C++/
│   │   └── Ejemplo-1-Carga-Análisis-Imágenes-OpenCV/
│   │       ├── Makefile           ← portable (pkg-config)
│   │       └── Makefile.profesor  ← el original del docente, sin cambios
│   └── CODIGO JOSUE/              ← mis propios ejercicios
│       ├── INFO.md
│       ├── Ejemplo-1-Adaptado-Analisis-Imagenes/
│       └── C-plus-plus-es-clave/CodigoPiramide/
├── UNIDADES/                      ← las 4 unidades: apuntes, ejemplos del docente, prácticas y evaluaciones
│   ├── README.md                  ← índice de lo que hay en cada unidad
│   ├── UNIDAD 1 - .../unidad1.md
│   ├── UNIDAD 2 - .../unidad2.md
│   ├── UNIDAD 3 - .../unidad3.md
│   └── UNIDAD 4 - .../unidad4.md
├── INTERCICLO/                    ← proyecto integrador, Parte I (Eco Boceto)
└── FINAL/                         ← proyecto final del segundo interciclo (Parte II)
```

## El código

| Proyecto | Origen | Qué hace | Qué se aprende |
|---|---|---|---|
| **Ejemplo-0** | Profesor | Clase `Utilidades` que imprime la serie de Fibonacci | Separar un programa en `.hpp`, `.cpp` y `Principal.cpp`, y compilar con `Makefile`. Resumen en [C++/info.md](C++/info.md) |
| **Ejemplo-1** | Profesor | Carga y muestra una imagen con OpenCV y recorre un dataset de animales guardando ancho, alto y canales en `data.csv` | `cv::Mat`, `imread`, `resize`, `imshow`, `waitKey`, `std::filesystem`, punteros. Explicado en [Conceptos/2.-OpenCV.md](Conceptos/2.-OpenCV.md) |
| **Ejemplo-1 adaptado** | Propio, con IA | Mismo análisis con validaciones, argumentos de línea de comandos y CSV con cabecera | Manejo de errores, `std::filesystem` seguro, RAII. Diferencias en su [README](C++/CODIGO%20JOSUE/Ejemplo-1-Adaptado-Analisis-Imagenes/README.md) |
| **CodigoPiramide** | Propio (lógica), con IA (código) | Imprime la pirámide `1 x 8 + 1 = 9` … `123456789 x 8 + 9 = 987654321` sin `if`, `while` ni `for` | Recursión, operador ternario, clases en varios archivos. Lógica en [piramide.md](C++/CODIGO%20JOSUE/C-plus-plus-es-clave/CodigoPiramide/piramide.md) |

## Compilar y ejecutar

| Proyecto | Comandos (desde su carpeta) |
|---|---|
| Ejemplo-0 | `make` y `make run` |
| Ejemplo-1 | `make` y `make run` (necesita OpenCV; abre una ventana y espera una tecla) |
| Ejemplo-1 adaptado | `make` y `./analisis.bin --ayuda` |
| CodigoPiramide | `make` y `make run` |

El `Makefile` del Ejemplo-1 detecta OpenCV con `pkg-config`; si hay varias versiones instaladas se elige con `make OPENCV_PKG=opencv5`. Los comandos de compilación a mano, para Bash y para Fish, están en la [guía del entorno](docs/GUIA_ENTORNO.md#3-compilar-y-ejecutar-cada-proyecto).

## Qué es de quién

El contenido se clasifica en cinco categorías (detalle por archivo en [docs/CONTEXTO_ACADEMICO.md](docs/CONTEXTO_ACADEMICO.md#4-procedencia-del-contenido-del-repositorio)):

1. **Explicado por el profesor:** `CODIGO VLADIMIR` (código, dataset, `Makefile.profesor`).
2. **Interpretación de los apuntes:** `unidad1.md`, `C++/info.md`, `Conceptos/2.-OpenCV.md`.
3. **Ejercicios propios:** la lógica de `CodigoPiramide` (del cuaderno).
4. **Mejoras con asistencia de IA:** el código de `CodigoPiramide`, el Ejemplo-1 adaptado, el Makefile portable, la documentación y la organización de Git.
5. **Pendiente de investigación:** OpenCV con CUDA/OpenCL/VTK, Unidades 2 a 4, vídeo de la clase.

## Por dónde leer

1. [Conceptos/1.-Concepto.md](Conceptos/1.-Concepto.md): qué es un `#include` y qué headers conviene conocer.
2. [C++/info.md](C++/info.md): cómo se organiza un proyecto en C++.
3. [Unidad 1](UNIDADES/UNIDAD%201%20-%20Formación%20y%20adquisición%20de%20imágenes/unidad1.md): la teoría de cómo se forma una imagen.
4. [Conceptos/2.-OpenCV.md](Conceptos/2.-OpenCV.md): cómo se representa esa imagen en código con OpenCV.
5. [docs/GUIA_ENTORNO.md](docs/GUIA_ENTORNO.md): para compilar, resolver errores y añadir ejercicios.

## Entorno

- Sistema operativo: CachyOS (basado en Arch Linux)
- Shell: Fish (los comandos también se dan para Bash/Zsh)
- Compilador: GCC / `g++` 16 con C++17
- Librería: OpenCV 5.0
- Editor: VS Code
- GPU: NVIDIA GeForce RTX 3060 Laptop. La aceleración por GPU (CUDA, OpenCL, VTK) está **pendiente**; ver la [guía](docs/GUIA_ENTORNO.md#7-aceleración-por-gpu-trabajo-posterior)
