# Unidad 1: Formación y adquisición de imágenes

> Volver al [README](../../README.md) · Fuentes y qué parte se leyó realmente: [docs/CONTEXTO_ACADEMICO.md](../../docs/CONTEXTO_ACADEMICO.md). Esta unidad responde a la pregunta: **¿cómo se forma una imagen y cómo se representa en un computador?** Es la base de todo lo que viene después.

## 1. Objetivos de la unidad

Al terminar la unidad se debe poder:

- Distinguir el Procesamiento Digital de Imágenes (PDI) de la Visión por Computador (VC) según el nivel de abstracción.
- Modelar matemáticamente la proyección 3D → 2D de una cámara.
- Calcular resolución, almacenamiento y aliasing en imágenes digitales.
- Convertir entre espacios de color RGB, escala de grises y HSV.
- Identificar las tendencias actuales del campo (2025–2026).

## 2. Contenido

| Módulo | Tema |
|---|---|
| 1.1 | Visión por Computador: historia y estado del arte |
| 1.2 | Sistema de visión humano |
| 1.3 | Modelo de cámara pinhole |
| 1.4 | Digitalización: muestreo y cuantificación |
| 1.5 | Espacios de color |

## 3. Ideas clave

### 3.1 PDI vs. Visión por Computador

| | PDI | VC |
|---|---|---|
| Qué hace | Transforma una imagen en otra imagen mejorada | Interpreta la escena, decide o actúa |
| Salida | Imagen filtrada, o descriptores, bordes, regiones | Etiqueta o acción |
| Ejemplos | Reducir ruido, realzar contraste, ecualizar el histograma, segmentar | Reconocer objetos, clasificar escenas, reconstruir en 3D, planificar en robótica |

La frontera no es rígida: en la práctica los sistemas combinan ambos niveles.

### 3.2 Modelo de cámara pinhole

Describe cómo un punto 3D del mundo se proyecta en un píxel de la imagen:

\[
s\,\tilde{\mathbf{p}} = \mathbf{K}\,[\mathbf{R} \mid \mathbf{t}]\,\tilde{\mathbf{P}}
\]

- `K`: matriz de parámetros **intrínsecos** de la cámara (distancia focal `fx`, `fy` y punto principal `cx`, `cy`).
- `[R | t]`: parámetros **extrínsecos**, la rotación y traslación de la cámara respecto al mundo.
- `s`: factor de escala (la profundidad `Zc`).

Con la cámara ya en su sistema de coordenadas, el cálculo es:

\[
x' = \frac{X_c}{Z_c}, \qquad y' = \frac{Y_c}{Z_c}, \qquad u = f_x\,x' + c_x, \qquad v = f_y\,y' + c_y
\]

### 3.3 Digitalización

Pasar de la imagen continua a una digital tiene dos pasos:

- **Muestreo** (discretización espacial): se convierte la imagen continua en una rejilla de píxeles. Para no perder información debe cumplirse el **teorema de Nyquist-Shannon**: `fs > 2 · fmax`. Si no se cumple aparece **aliasing** (por ejemplo, el efecto Moiré).
- **Cuantificación** (discretización de amplitud): cada píxel toma un valor entero. Con `k` bits por píxel hay `G = 2^k` niveles.

| Profundidad | Niveles | Tipo |
|---|---|---|
| 1 bit | 2 | Binaria (blanco y negro) |
| 8 bits | 256 | Escala de grises |
| 24 bits | 16,7 millones | Color verdadero (RGB, 3 canales × 8 bits) |

**Almacenamiento sin compresión:**

\[
b = M \times N \times k \quad \text{(bits)}
\]

donde `M × N` son las dimensiones en píxeles y `k` la profundidad de bits por píxel.

### 3.4 Espacios de color

- **RGB**: cubo aditivo; es la base del hardware (pantallas, sensores).
- **Escala de grises**: `I = 0,299 R + 0,587 G + 0,114 B`.
- **HSV**: cilindro perceptual (tono, saturación, valor); más robusto ante cambios de iluminación.

### 3.5 Una imagen es una matriz

Una imagen en escala de grises es una matriz de `M` filas y `N` columnas. En una imagen a color se añade el número de **canales** (3 o 4). Cada valor se guarda con 1 byte (0–255) o con 2 bytes (65 535 niveles). En archivos de texto, el formato NETPBM representa imágenes tanto en ASCII como en binario.

## 4. Ejercicio de cálculo: tamaño en memoria

Imagen de 2048 filas × 2048 columnas, 3 canales, cada valor de tipo `int` (4 bytes):

\[
\text{Tamaño} = \text{filas} \cdot \text{columnas} \cdot \text{bytes} \cdot \text{canales} = 2048 \cdot 2048 \cdot 4 \cdot 3 = 50\,331\,648 \text{ bytes}
\]

Es decir, 49 152 KiB = **48 MiB**.

Referencia de tamaños de tipos: `byte` = 1 byte, `short` = 2, `int` = 4, `long` = 8, `float` = 4, `double` = 8.

## 5. Cómo se conecta con el código

| Teoría | En el código |
|---|---|
| Imagen = matriz de `M` filas × `N` columnas | `cv::Mat`: `imagen.rows`, `imagen.cols` |
| Canales (1 en grises, 3 en color) | `imagen.channels()`; `imread(...)` carga a color por defecto y `IMREAD_GRAYSCALE` carga en 1 canal |
| 8 bits por canal (256 niveles) | Tipo `CV_8UC3`: 8 bits sin signo, 3 canales (`uchar`, igual que `uint8_t` del [Concepto 1](../../Conceptos/1.-Concepto.md)) |
| Almacenamiento `filas · columnas · canales · bytes` | Una imagen de 500 × 463 a color ocupa 500 · 463 · 3 = 694 500 bytes en memoria |
| RGB | OpenCV guarda los canales en orden **BGR** |
| Muestreo / resolución | `resize(imagen, imagen, Size(), 0.7, 0.7)` reduce la resolución al 70 % |

Material de código relacionado:

- **[Ejemplo-1](../../C++/CODIGO%20VLADIMIR/Ejemplo-1-Carga-Análisis-Imágenes-OpenCV/Principal.cpp)**: carga una imagen, imprime ancho, alto y canales, y recorre un dataset de animales guardando esos datos en `data.csv`. Es exactamente medir `M`, `N` y canales de muchas imágenes.
- **[Ejemplo-1 adaptado](../../C++/CODIGO%20JOSUE/Ejemplo-1-Adaptado-Analisis-Imagenes/README.md)**: versión propia (con IA) del mismo análisis, con validaciones y argumentos de línea de comandos.
- **[Conceptos/2.-OpenCV.md](../../Conceptos/2.-OpenCV.md)**: explicación de `cv::Mat` y del ejemplo.
- **[Ejemplo-0](../../C++/info.md)**: estructura de un proyecto en C++ (base para los demás ejemplos).
- **[CodigoPiramide](../../C++/CODIGO%20JOSUE/C-plus-plus-es-clave/CodigoPiramide/piramide.md)**: ejercicio propio de práctica de C++ (recursión sin ciclos).

## 6. Historia y estado del arte (resumen)

| Año | Hito |
|---|---|
| 1920s | Sistema Bartlane: imágenes en 5 niveles de gris para transmisión transatlántica |
| 1950 | J. J. Gibson: concepto de flujo óptico |
| 1957 | Russell Kirsch escanea la primera imagen digital (176 × 176 píxeles) |
| 1963 | Lawrence Roberts (MIT): información 3D a partir de imágenes 2D |
| 1966 | Proyecto de verano del MIT: inicio formal del reconocimiento de patrones visuales |
| 1970s | David Marr: marco de tres niveles (computacional, algorítmico, implementación) |
| 1980–90s | Algoritmos clásicos: calibración de cámaras, geometría epipolar, estéreo |
| 2012 | AlexNet gana ImageNet; las redes convolucionales desplazan a los métodos clásicos |
| 2025–26 | Modelos de fundación (SAM, DINOv2), Vision Transformers, multimodalidad, Edge AI |

## 7. Material de clase usado

- Presentación *Unidad 1: Visión por Computador, Formación y Adquisición de Imágenes*.
- Apuntes *Fundamentos de la conformación de imágenes*.
- Tutorial *Visión por computador en Android con OpenCV y OpenCL* (instalación de OpenCV con aceleración por GPU en CachyOS; se usará más adelante).

## 8. Referencias

- Szeliski, R. (2022). *Computer Vision: Algorithms and Applications* (2.ª ed.). Springer.
- González, R. y Woods, R. (2018). *Digital Image Processing* (4.ª ed.). Pearson.
- Marr, D. (1982). *Vision*. W. H. Freeman.
- Zhang, Z. (2000). A flexible new technique for camera calibration. *IEEE TPAMI*.
- Oppenheim, A. y Schafer, R. (2010). *Discrete-Time Signal Processing*. Pearson.

## 9. Contenido de esta carpeta

- `EJEMPLOS DE CODIGO-VLADi-unidad1/`: ejemplos del docente 0 a 3 (estructura de un proyecto, carga y análisis de imágenes con su dataset, escala de grises y vídeo, espacio HSV y binarización por umbral de color).
- `Boletín de Prácticas 1/`: Práctica 1 (entropía y perturbaciones) en tres versiones: `Practica_1_UPS_COMPLETA`, `Practica_1_UPS_LaTeX_v2` y `Practica_1_Entropia_ULTRA`.
