# Contexto académico

> Volver al [README](../README.md) · Guía técnica: [GUIA_ENTORNO.md](GUIA_ENTORNO.md)

Este documento es el **índice de fuentes** del repositorio: de dónde sale cada cosa, cómo se relacionan entre sí y qué parte es del profesor, qué parte es interpretación y qué parte es propia o asistida por IA.

## 1. La materia

- **Materia:** Visión por Computador, Universidad Politécnica Salesiana.
- **Docente:** Vladimir Robles (usuario de GitHub `vlarobbyk`).
- **Unidades:**
  1. Formación y adquisición de imágenes.
  2. Operaciones y preprocesamiento de imágenes.
  3. Extracción de características.
  4. Fundamentos de descriptores avanzados y reconocimiento de patrones.
- **Lenguaje de trabajo:** C++ con OpenCV.

No se registran aquí fechas de entrega ni criterios de evaluación porque no constan en el material disponible.

## 2. Fuentes y qué se leyó realmente

El material de clase está en una carpeta local (`MATERIAL DE CLASE`) que **no forma parte del repositorio**.

| Fuente | De quién | Estado de lectura |
|---|---|---|
| `Unidad-1.pdf` (26 diapositivas): contenido, objetivos, historia, estado del arte, ejemplo de proyección pinhole, muestreo y cuantificación, resumen | Docente | Leído en texto. Se tomaron objetivos, estructura de módulos, fórmulas, ejemplos de cálculo, hitos históricos y resumen. Los módulos 1.2 (sistema de visión humano) y 1.5 (espacios de color) **no se leyeron en detalle** |
| `Fundamentos-Conformación-Imágenes-….pdf` (3 páginas, apuntes de clase) | Docente / clase | Leído en texto: imagen como matriz, NETPBM, blanco y negro, grises, color, y el ejercicio de tamaño en memoria. Las partes que son dibujos no se interpretaron |
| `Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (38 páginas) | Docente | **Solo se leyeron el resumen y la primera sección** (instalación de CUDA y cuDNN en CachyOS). El resto (OpenCV desde fuente, VTK, ejemplo en C++, Android) no se ha analizado |
| `Ejemplo-0` y `Ejemplo-1` (código) | Docente | Leídos y compilados por completo |
| Fotos del cuaderno de las clases 1 y 2 | Estudiante | **No se usaron.** Solo se usó una foto con la lógica del ejercicio de la pirámide |
| `ClaseViernes.mp4` (vídeo de la clase) | Docente | **No se ha visto ni transcrito** |
| Repositorio del docente `vlarobbyk/Computer-Vision-on-Android-with-OpenCV-and-OpenCL` | Docente | **No se ha consultado** |

## 3. Cómo se relaciona todo

```text
Unidad 1 (teoría)                  Fundamentos de la imagen            Código
────────────────                   ───────────────────────            ──────
1.4 Digitalización        ───►     Imagen = matriz M × N        ───►  cv::Mat: rows, cols
  muestreo / cuantificación        canales, 1 byte = 256 niveles       CV_8UC3, uchar / uint8_t
  b = M × N × k bits               tamaño = filas·columnas·bytes·canales
                                                                       Ejemplo 1: mide ancho, alto
1.5 Espacios de color     ───►     Color = combinación de canales      y canales de muchas imágenes
  RGB, grises, HSV                                                     (orden BGR en OpenCV)

                          Ejemplo 0: estructura de un proyecto C++ (.hpp / .cpp / Makefile)
                                     → base de todos los demás ejemplos y de CODIGO JOSUE

                          Tutorial CUDA / OpenCL / VTK / Android
                                     → entorno con aceleración por GPU para unidades posteriores.
                                       Todavía NO se ha reproducido (ver GUIA_ENTORNO.md, sección GPU)
```

- La **Unidad 1** explica cómo se forma y se digitaliza una imagen; los **fundamentos** concretan que es una matriz con canales y calculan su tamaño en memoria.
- El **Ejemplo 1** lo materializa en código: `imread` carga la matriz, `rows`/`cols`/`channels()` dan sus dimensiones y el CSV resume un dataset.
- El **Ejemplo 0** no es de visión: enseña cómo organizar el código para que los demás ejemplos sean mantenibles.
- El **tutorial** prepara el equipo para las unidades posteriores, donde el procesamiento pesado se acelera con GPU.

## 4. Procedencia del contenido del repositorio

Las cinco categorías, archivo por archivo:

### 4.1 Contenido explicado o entregado por el profesor

| Archivo | Nota |
|---|---|
| `C++/CODIGO VLADIMIR/Ejemplo-0-…/` (código) | Sin cambios |
| `C++/CODIGO VLADIMIR/Ejemplo-1-…/Principal.cpp`, `San-Basilio.jpg`, `animal dataset/`, `data.csv` | Sin cambios |
| `C++/CODIGO VLADIMIR/Ejemplo-1-…/Makefile.profesor` | Makefile original del docente, conservado idéntico |

### 4.2 Interpretaciones de los apuntes

| Archivo | Nota |
|---|---|
| `UNIDADES/UNIDAD 1 - …/unidad1.md` | Resumen de la presentación y de los apuntes de fundamentos; organización y conexión con el código son interpretación |
| `C++/info.md` | Explicación línea por línea del Ejemplo 0 |
| `Conceptos/2.-OpenCV.md` | Explicación del Ejemplo 1 y de OpenCV |

### 4.3 Ejercicios propios

| Archivo | Nota |
|---|---|
| `C++/CODIGO JOSUE/C-plus-plus-es-clave/CodigoPiramide/` | La **idea y la lógica** (fórmula `n × 8 + (b+1)`, construcción de `n` multiplicando por 10, restricción de no usar `if`/`while`/`for`) son del estudiante, tomadas de su cuaderno. El código en sí se escribió con asistencia de IA (ver 4.4) |

### 4.4 Mejoras hechas con asistencia de IA

| Archivo | Qué se hizo |
|---|---|
| `C++/CODIGO JOSUE/C-plus-plus-es-clave/CodigoPiramide/*.cpp, *.hpp` | Implementación del ejercicio a partir de la lógica del estudiante |
| `C++/CODIGO JOSUE/C-plus-plus-es-clave/CodigoPiramide/piramide.md` | Documentación de la lógica del cuaderno |
| `C++/CODIGO JOSUE/Ejemplo-1-Adaptado-Analisis-Imagenes/` | Versión adaptada del Ejemplo 1, con validaciones y argumentos de línea de comandos |
| `C++/CODIGO VLADIMIR/Ejemplo-1-…/Makefile` | Makefile portable con `pkg-config` (el original está en `Makefile.profesor`) |
| `Conceptos/1.-Concepto.md`, `Conceptos/2.-OpenCV.md` | Texto de apoyo, a partir de conversaciones con IA y revisado |
| `README.md`, `docs/`, `UNIDAD */unidad*.md`, `C++/info.md`, `C++/CODIGO JOSUE/INFO.md` | Redacción y organización |
| `.gitignore`, conversión del gitlink | Reparación de la organización Git |
| `INTERCICLO/Proyecto-Interciclo-Estelas/` | Proyecto interciclo de estelas temporales: código, pruebas y documentación a partir de la consigna del estudiante y de los ejemplos del docente (qué viene de cada ejemplo: `docs/CORRESPONDENCIA_CLASE.md` del proyecto) |

### 4.5 Temas pendientes de investigación

- Reproducir el tutorial del docente: OpenCV con CUDA/OpenCL/VTK (hoy el OpenCV instalado **no** tiene CUDA; `cudnn` no está instalado).
- Leer el tutorial completo (OpenCV desde fuente, VTK, aplicación Android).
- Contenido de las Unidades 2, 3 y 4: aún no se ha visto en clase, por lo que esos archivos son marcadores.
- Módulos 1.2 y 1.5 de la Unidad 1 en detalle, y los apuntes del cuaderno de las clases 1 y 2.
- Ver el vídeo de la clase y contrastarlo con lo documentado.
- Validar visualmente `imshow` en el escritorio (hasta ahora solo se probó en modo sin ventana).

## 5. Reglas para mantener la separación

- `CODIGO VLADIMIR` solo recibe cambios mínimos de compatibilidad; el original se conserva (por ejemplo, `Makefile.profesor`).
- Todo experimento propio va en `CODIGO JOSUE`.
- Cada archivo nuevo debe poder clasificarse en una de las categorías de la sección 4.
- Nunca se escriben resultados de experimentos que no se hayan ejecutado.
