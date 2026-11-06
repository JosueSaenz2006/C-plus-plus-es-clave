# Estelas temporales con OpenCV — Proyecto interciclo

**Sistema de generación de estelas temporales mediante segmentación y análisis de movimiento en vídeo utilizando OpenCV.**
Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev.

El programa toma vídeo de una webcam o de un archivo, separa a la persona del fondo y deja copias semitransparentes de sus posiciones anteriores que se desvanecen con el tiempo, con la persona actual nítida encima y el fondo intacto. Solo se repiten las siluetas, nunca el fotograma completo.

![Original (izquierda) y composición con estelas (derecha)](resultados/comparacion_esquiva_t100.png)

Vídeo de la demostración lado a lado: [`resultados/demo_comparacion.mp4`](resultados/demo_comparacion.mp4).

## Requisitos

- Linux con `g++` (C++17), CMake ≥ 3.16 y OpenCV con los módulos `core`, `imgproc`, `imgcodecs`, `highgui` y `videoio`.
- Probado en CachyOS con GCC 16.2.1, CMake 4.4.4 y OpenCV 5.0.0 (paquete `opencv` de pacman) y con la webcam integrada del portátil (640×480 a 30 fps). No se probó con OpenCV 4.
- En una sesión Wayland las ventanas se abren por XWayland: con Wayland nativo, OpenCV 5 + Qt mostraba la imagen en 1×1. Para elegir otra plataforma: `QT_QPA_PLATFORM=wayland ./build/vision.bin`.

## Compilar

Desde esta carpeta:

```bash
cmake -S . -B build
cmake --build build -j
```

Genera `build/vision.bin` (la aplicación) y `build/pruebas.bin` (las pruebas). No hay `Makefile` aparte: `cmake --build` ya usa `make` por debajo.

## Usar con la webcam

1. Conecte la webcam y compruebe que el sistema la ve: `ls /dev/video*`.
2. Fije la cámara (trípode o una superficie estable): **si la cámara se mueve, el efecto no funciona**. Use un fondo sin movimiento, buena luz y, si puede, ropa que contraste con el fondo. Con la cámara de un portátil, aléjese 2–3 m: si está muy cerca ocupa casi toda la imagen.
3. Ejecute `./build/vision.bin` (`./build/vision.bin 1` para una segunda cámara). Para grabar el resultado añada `--salida mis_estelas.avi`.
4. Tiene **3 segundos para salir del encuadre**. Después se promedian 30 fotogramas de la escena vacía; la consola muestra `Fondo calibrado…` y desaparece el aviso rojo de la ventana.
5. Entre en la escena y muévase de lado con rapidez. Ajuste los trackbars (tabla de abajo): los de la segmentación están en `Depuracion`, junto a la máscara, y los del efecto en `Composicion`.
6. Si cambió la luz, se movió la cámara o ve una mancha fija donde estaba al arrancar (el fondo se capturó con usted dentro): salga de la escena y pulse `f` para recapturar el fondo.
7. `g` guarda la imagen actual en PNG; ESC o `q` termina y cierra bien el vídeo de salida (Ctrl+C también).

Las webcams ajustan solas la exposición y el balance de blancos cuando alguien entra en la escena, y ese cambio global aparece como "sujeto". Si ocurre, suba el `Umbral`, recalibre con `f` o desactive la exposición automática: `v4l2-ctl -d /dev/video0 --list-ctrls` muestra los controles de su cámara (los nombres cambian de un modelo a otro; esto no se verificó en ninguna cámara real).

## Usar con un archivo de vídeo

```bash
./build/vision.bin mi_video.mp4                              # con ventanas
./build/vision.bin mi_video.mp4 --salida estelas.avi         # además exporta el resultado
./build/vision.bin mi_video.mp4 --sin-ventanas --salida estelas.avi   # sin interfaz gráfica
```

El vídeo debe grabarse con la cámara fija y empezar con **un segundo de escena vacía** (los primeros 30 fotogramas forman el fondo). `--salida` con `.avi` usa MJPG y con `.mp4` usa mp4v. `./build/vision.bin --ayuda` muestra todas las opciones.

## Controles

| Ventana | Trackbar | Inicial | Para qué sirve |
|---|---|---|---|
| Depuracion | Umbral | 35 | Diferencia mínima con el fondo. Súbalo si aparece ruido; si el cuerpo o la cara salen con huecos, bájelo o use Canny y Relleno |
| Depuracion | Kernel | 7 | Limpieza morfológica (apertura y cierre) |
| Depuracion | Canny | 30 | Suma a la máscara los bordes nuevos del sujeto (contorno, ojos, boca): recupera la cara cuando su color se parece a la pared. Es el umbral bajo de Canny (el alto es el doble); 0 = apagado |
| Depuracion | Relleno | 0 | 1 = rellena cada columna entre lo más alto y lo más bajo del sujeto. Útil sentado frente a la cámara; con los brazos abiertos rellena de más |
| Composicion | Estelas | 6 | Cantidad máxima de siluetas anteriores (0 = sin estelas) |
| Composicion | Separacion | 6 | Fotogramas entre una silueta y la siguiente; más alto = siluetas más separadas |
| Composicion | Intensidad | 70 | Opacidad (%) de la silueta más reciente; bájela para estelas más transparentes |
| Composicion | Borroso | 5 | Desenfoque de cada estela: más alto = copias más fantasmales |
| Composicion | Difuminado | 10 | Contorno suave: la estela se funde con el fondo en vez de verse recortada |
| Composicion | Efecto | 1 | 0 = vídeo original, 1 = con estelas |

Borroso y Difuminado se aplican al guardar cada estela: al mover esas barritas, el cambio aparece en las estelas nuevas (en un segundo, aproximadamente, todas lo usan).

| Tecla | Acción |
|---|---|
| ESC / `q` | Salir |
| `f` | Recapturar el fondo (con cámara, espera 3 s) |
| `p` / espacio | Pausar |
| `g` | Guardar la composición como `captura_<n>.png` |

La ventana `Composicion` muestra el resultado a 960 px de ancho; el vídeo exportado y las capturas conservan la resolución original. La ventana `Depuracion` muestra el fotograma original, la máscara del sujeto (en rojo, los bordes de Canny que se le sumaron), la diferencia entre fotogramas consecutivos (como en el Ejemplo 5 de clase, para comparar) y el fondo de referencia.

## Pruebas

```bash
cd build
ctest --output-on-failure        # 16 pruebas, no necesitan cámara, monitor ni internet
./pruebas.bin ./vision.bin       # tabla con esperado, observado y evidencia → pruebas_salida/reporte.md
```

Resultado de la última ejecución: **16 de 16 pasan** (detalle en [docs/PRUEBAS.md](docs/PRUEBAS.md)).

## Demostración reproducible

La prueba T12 genera un vídeo sintético (una persona esquemática que esquiva proyectiles virtuales) y lo procesa con `vision.bin`:

- Entrada: `build/pruebas_salida/T12/demo_entrada.avi`
- Salida: `build/pruebas_salida/T12/demo_estelas.avi`

Para verla con la interfaz y mover los trackbars: `./build/vision.bin build/pruebas_salida/T12/demo_entrada.avi`.

## Estructura

```text
Proyecto-Interciclo-Estelas/
├── Principal.cpp      ← punto de entrada: argumentos, ventanas, trackbars, teclas y exportación
├── Utilidades.hpp     ← struct Estela y clase GeneradorEstelas (como el Ejemplo 0)
├── Utilidades.cpp     ← calibración del fondo, segmentación, historial y composición
├── CMakeLists.txt     ← compila vision.bin y pruebas.bin y registra las 16 pruebas en CTest
├── tests/Pruebas.cpp  ← pruebas automáticas con fotogramas sintéticos
├── docs/
│   ├── FUNDAMENTO_TECNICO.md    ← objetivos, teoría, algoritmo, fórmula alfa, limitaciones y mejoras
│   ├── CORRESPONDENCIA_CLASE.md ← qué viene de los ejemplos del docente y qué es extensión
│   └── PRUEBAS.md               ← entorno, comandos y resultados reales
└── resultados/        ← evidencias de la ejecución final (imágenes, vídeo y registros)
```

## Origen del contenido

El código y la documentación se escribieron con asistencia de IA (Claude) a partir de la consigna del estudiante y de los ejemplos del docente. La técnica de cada parte (ejemplo de clase o extensión) se detalla en [docs/CORRESPONDENCIA_CLASE.md](docs/CORRESPONDENCIA_CLASE.md). Los ejemplos originales del docente no se modificaron.
