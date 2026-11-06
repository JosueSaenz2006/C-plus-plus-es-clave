# Correspondencia con los ejemplos de clase

> Volver al [README](../README.md) · Fundamento: [FUNDAMENTO_TECNICO.md](FUNDAMENTO_TECNICO.md) · Pruebas: [PRUEBAS.md](PRUEBAS.md)

Este documento separa lo que proviene de los ejemplos del docente (Dr. Vladimir Robles Bykbaev) de lo que es ampliación propia de este proyecto. Todo lo que se afirma aquí sobre los ejemplos se comprobó leyendo su código fuente (auditoría del 5 de noviembre de 2026).

## 1. Material revisado

| Material | Dónde se encontró | Qué se revisó |
|---|---|---|
| Ejemplo 0 (ZIP) | `UNIDAD1/MATERIAL DE CLASE/` y `C++/CODIGO VLADIMIR/Ejemplo-0-…` | Completo: `Utilidades.hpp`, `Utilidades.cpp`, `Principal.cpp`, `Makefile` |
| Ejemplo 1 (ZIP) | Ídem | `Principal.cpp` y `Makefile.profesor` (el original; `Makefile` es la adaptación portable del estudiante) |
| Ejemplo 2 | Solo la carpeta extraída (no hay ZIP) | `Principal.cpp.profesor` (original), `CMakeLists.txt`, `Makefile.profesor` y su diferencia con la versión adaptada |
| Ejemplo 3 | Solo la carpeta extraída | `Principal.cpp` y `CMakeLists.txt`. **No hay copia del original**: el archivo ya incluye las adaptaciones del estudiante (abrir un vídeo por argumento y `if(frame.empty()) break;`), reconocibles porque son idénticas a las de los Ejemplos 2 y 5 |
| Ejemplo 4 | Carpeta extraída | `Principal.cpp.profesor` (ecualización de histograma). No se usa en el proyecto |
| Ejemplo 5 | Carpeta extraída | `Principal.cpp.profesor` (original), `CMakeLists.txt` y su diferencia con la versión adaptada |
| Ejemplos 6 y 7 | Carpetas extraídas | `Principal.cpp` (con las mismas adaptaciones del estudiante) y `CMakeLists.txt` |
| `Unidad-1.pdf` (26 diapositivas) | `MATERIAL DE CLASE/` | Texto extraído de 1.4 (muestreo, cuantificación, `b = M × N × k`); búsqueda de términos en el resto (1.3 cámara estenopeica, 1.5 espacios de color) |
| `Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (38 páginas) | `MATERIAL DE CLASE/` | Solo búsqueda de texto: describe `cv::UMat` y OpenCL. No se usó |
| `Vision_Parte2.pdf` | — | **No se encontró** en el equipo |
| `referencias_profesor/` | — | **No existe**; se usaron las ubicaciones anteriores |
| ZIP de los Ejemplos 2, 3 y 5 | — | **No se encontraron** como ZIP; solo sus carpetas extraídas en el repositorio |

Los ejemplos originales no se modificaron.

## 2. Convenciones del docente que se mantienen

- `Principal.cpp` como punto de entrada con `int main(int argc, char *argv[])`.
- Una clase declarada en `Utilidades.hpp` e implementada en `Utilidades.cpp` (Ejemplo 0); los valores por defecto de los parámetros van solo en el `.hpp` (como `serieFibonacci(int = 17)`).
- `using namespace std;` y `using namespace cv;`, y los mismos `#include` comentados (`core/core.hpp`, `highgui/highgui.hpp`, `imgproc/imgproc.hpp`, `imgcodecs/imgcodecs.hpp`, `videoio/videoio.hpp`).
- Ejecutable `vision.bin`; `CMakeLists.txt` con `cmake_minimum_required(VERSION 3.16)`, C++17, `find_package(OpenCV REQUIRED COMPONENTS …)` y los tres `message(STATUS …)`.
- Bucle de vídeo con `video >> frame`, `imshow`, `waitKey(23)` y ESC (27) para salir; `flip(frame, frame, 1)` para la webcam.
- Trackbars con `createTrackbar(nombre, ventana, nullptr, máximo)`, `setTrackbarPos` para el valor inicial y `getTrackbarPos` en cada fotograma (Ejemplo 3).
- Lienzo con varias vistas copiadas en rectángulos (`copyTo(lienzo(Rect(…)))`, Ejemplos 5 a 7).
- Un `struct` para agrupar los datos de cada elemento (`DATA` en el Ejemplo 1 → `Estela`).
- Recorrido de píxeles con `Mat::at` en dos bucles anidados (Ejemplos 2 a 5).

## 3. Fragilidades encontradas en los ejemplos y cómo se evitan

| Ejemplo | Fragilidad (comprobada en el código) | En este proyecto |
|---|---|---|
| 2 y 5 (originales) | `video >> frame` sin comprobar `frame.empty()`: al terminar un vídeo o desconectarse la cámara, `flip`/`resize` reciben una imagen vacía | `if(frame.empty()) break;` (prueba T11) |
| 1, 2, 5 | `imread` sin comprobar el resultado antes de `resize`/`equalizeHist` | La entrada se valida: el archivo debe existir y `isOpened()` debe ser verdadero (T10) |
| 2, 3, 5, 6, 7 | Si `VideoCapture` no abre, el programa termina sin decir nada (`if(video.isOpened())` sin `else`) | Mensaje `ERROR: No se pudo abrir la cámara …` y código de salida 1 (T09) |
| 7 | El trackbar "Kernel" admite 0, y `getStructuringElement(MORPH_CROSS, Size(0,0))` lanza `cv::Exception` (comprobado: falla la aserción `anchor.inside(Rect(0, 0, ksize.width, ksize.height))`) | El tamaño se limita a un impar ≥ 1 en `normalizarParametros()` (T08 prueba 0, −1, 2 y 999) |
| `CMakeLists.txt` y `Makefile.profesor` | Rutas fijas `/home/vlarobbyk/aplicaciones/Librerias/opencvi` | `find_package(OpenCV)` sin rutas fijas |
| 5 | `absdiff` entre fotogramas consecutivos detecta **cambios**, no al sujeto completo | Se conserva solo como vista comparativa y se mide en T14 |
| 2 | `Mat::zeros(Size(frame.cols, frame.rows), …)` antes de leer el primer fotograma (matriz 0×0) | Inocuo en el ejemplo porque se reasigna dentro del bucle; aquí no se repite |

## 4. Matriz de correspondencia

**Origen**: *Ejemplo* = la técnica está en el código del docente; *Extensión* = no aparece en los ejemplos revisados (verificado con `grep` sobre todos los `Principal.cpp`).

| Técnica | Dónde aparece en clase | Uso en este proyecto | Origen |
|---|---|---|---|
| Proyecto en `.hpp` / `.cpp` / `Principal.cpp` con una clase | Ej. 0 | `GeneradorEstelas` en `Utilidades.hpp` y `Utilidades.cpp` | Ejemplo |
| `cv::Mat`, `rows`, `cols`, `channels()` | Ej. 1 | Fotogramas `CV_8UC3`, máscaras `CV_8UC1` | Ejemplo |
| `struct` de datos | Ej. 1 (`DATA`) | `struct Estela` (silueta, máscara, fotograma, tiempo) | Ejemplo, adaptado |
| `VideoCapture(0)`, `>>`, `flip`, `waitKey(23)`, ESC | Ej. 2, 3, 5 | Bucle principal | Ejemplo |
| Abrir un vídeo pasado por argumento | Adaptación previa del estudiante en las copias de los Ej. 2, 3, 5, 6, 7 (no está en los originales 2 y 5) | `./vision.bin video.mp4`; además un número abre esa cámara | Adaptación del estudiante |
| `namedWindow`, `imshow` | Ej. 1 a 7 | Ventanas `Composicion` y `Depuracion` | Ejemplo |
| `cvtColor` | Ej. 2, 3, 5 | `COLOR_GRAY2BGR` para mostrar máscaras en el lienzo | Ejemplo |
| `inRange` en HSV (umbral de color) | Ej. 3 | **No se usa**: el umbral se aplica a la diferencia con el fondo, que no depende del color de la ropa | — |
| `createTrackbar`, `setTrackbarPos`, `getTrackbarPos` | Ej. 3, 7 | Umbral, Kernel, Canny, Relleno (ventana Depuracion); Estelas, Separacion, Intensidad, Borroso, Difuminado, Efecto (ventana Composicion) | Ejemplo |
| Recorrido de píxeles con `at<>` | Ej. 2, 3, 4, 5 | Conservar o descartar cada píxel según su región en `segmentar()`; buscar lo más alto y lo más bajo de cada columna para el relleno vertical | Ejemplo |
| `absdiff` | Ej. 5 (con el fotograma anterior) | (a) Resta con un **fondo de referencia**; (b) con el fotograma anterior solo para comparar (vista y T14) | Ejemplo + extensión |
| Guardar el fotograma anterior (`anterior = gris.clone()`) | Ej. 5 | `suaveAnterior`; y un historial de varias siluetas en una `deque` | Ejemplo + extensión |
| `medianBlur` | Ej. 5 | No se usa: se eligió `GaussianBlur` (Ej. 6) antes de restar | Alternativa de clase |
| `GaussianBlur` | Ej. 6, 7 | Suavizado 5×5 del fotograma y del fondo; Borroso y Difuminado de cada estela | Ejemplo + extensión |
| `addWeighted` | Ej. 6, 7 (gradiente con 0.5 y 0.5) | Primera versión de la mezcla de estelas; se reemplazó por `blendLinear` para tener una opacidad por píxel. T06 lo usa como contraejemplo | Ejemplo, reemplazado |
| `getStructuringElement` + `morphologyEx` | Ej. 7 (`MORPH_ERODE`, cruz) | Apertura y cierre con elemento elíptico | Ejemplo + extensión |
| Lienzo de vistas con `copyTo` en `Rect` | Ej. 5, 6, 7 | Ventana de depuración 2×2 | Ejemplo |
| `putText`, `imwrite` | Ej. 4, 5 | Títulos del lienzo, aviso de calibración, tecla `g` | Ejemplo |
| Muestreo, cuantificación de 8 bits, `b = M × N × k`, espacios de color | `Unidad-1.pdf` (1.4, 1.5) | Imágenes BGR de 8 bits por canal; cálculo de memoria del historial | Teoría |
| `threshold` | No aparece | Binarizar la diferencia | Extensión |
| `Canny` | No aparece (se apoya en el `GaussianBlur` y el `Sobel` del Ej. 6) | Bordes nuevos del sujeto: recuperan la cara cuando se parece a la pared | Extensión |
| `distanceTransform` | No aparece | Limitar los bordes de Canny a los que están cerca del sujeto | Extensión |
| `accumulate` (promedio de fotogramas) | No aparece | Calibración del fondo | Extensión |
| `findContours` + `drawContours` (relleno) | No aparece | Tapar huecos del cuerpo | Extensión |
| `connectedComponentsWithStats` | No aparece | Descartar regiones pequeñas por área y obtener el recuadro del sujeto | Extensión |
| `std::deque` (buffer acotado) | No aparece (el Ej. 1 usa `vector`) | Historial de estelas | Extensión |
| `copyTo` con máscara | No aparece (solo `copyTo` a una ROI) | Poner el sujeto actual encima de las estelas | Extensión |
| `blendLinear` (mezcla con una opacidad por píxel) | No aparece | Composición de cada estela con su contorno suave | Extensión |
| Desenfoque normalizado (`GaussianBlur` de la silueta ÷ `GaussianBlur` de la máscara) | No aparece | Borroso y Difuminado sin halos oscuros | Extensión |
| `VideoWriter` | No aparece | Exportación con `--salida` | Extensión |
| Pruebas automáticas con CTest | No aparece | `tests/Pruebas.cpp`, 16 pruebas | Extensión |

## 5. Lo que no se tomó de clase y por qué

- **`BackgroundSubtractorMOG2`**: no aparece en los ejemplos y se dejó fuera. Su modelo de fondo se actualiza continuamente, así que una persona que se queda quieta termina absorbida por el fondo y deja de producir siluetas; el fondo de referencia fijo es determinista y se puede probar con máscaras conocidas.
- **OpenCL / `cv::UMat`** (tutorial del docente): el procesamiento ya es más rápido que el vídeo (170 fotogramas de 640×360 en 0,70 s, prueba T11; con la webcam a 30 fps procesó 230 fotogramas en 8 s, contando el arranque), así que no hizo falta.
