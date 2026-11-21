# Estelas temporales con OpenCV — Proyecto integrador, Parte I

Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev.

El programa toma vídeo de una webcam o de un archivo y deja una **estela de las posiciones anteriores** del sujeto, inspirada en el efecto del vídeo "Descubriendo mis habilidades" de Fernanfloo. Tiene dos modos:

| Modo | Qué hace | Estado |
|---|---|---|
| `eco` (por defecto) | Eco temporal de fotogramas completos: suma ponderada de N capas separadas Δ fotogramas. Con **boceto** activado, cada fotograma se convierte antes en un dibujo a lápiz con 4 filtros y un kernel de bordes propio (DoG), al estilo de *Take on Me* | Etapa 1 del integrador (efecto y diseño matemático) |
| `siluetas` (experimental) | Versión del interciclo: recorta al sujeto restando un fondo de referencia y compone solo sus siluetas | Se conserva sin cambios |

![Original | preset de referencia (5 capas iguales) | eco con boceto](resultados/etapa1_original_referencia_boceto_t100.png)

Vídeo de la demostración (original | referencia | boceto): [`resultados/etapa1_demo_eco.mp4`](resultados/etapa1_demo_eco.mp4).

Todavía no están hechos el pipeline OpenCL (`cv::UMat`), la vista 3D con VTK ni la app Android (Etapas 2 a 4).

## Requisitos

- Linux con `g++` (C++17), CMake ≥ 3.16 y OpenCV con los módulos `core`, `imgproc`, `imgcodecs`, `highgui` y `videoio`.
- **Versión principal: OpenCV 4.14** compilado según el tutorial del docente, en `~/vision-computador/librerias/opencv-4.14.0-cuda`. Si no existe esa carpeta, CMake usa el OpenCV del sistema; el proyecto también compila y pasa las pruebas con OpenCV 5.0.
- Interfaz: OpenCV 4.14 usa GTK3 y OpenCV 5.0 usa Qt6. Con Qt en una sesión Wayland las ventanas se abren por XWayland, porque con Wayland nativo la imagen se veía de 1×1; para elegir otra plataforma: `QT_QPA_PLATFORM=wayland ./build/vision.bin`.

## Compilar

Desde esta carpeta:

```bash
cmake -S . -B build                                            # OpenCV 4.14 si está instalado
cmake -S . -B build -DOpenCV_DIR=/usr/lib/cmake/opencv5        # o el OpenCV 5.0 del sistema
cmake --build build -j
```

Genera `build/vision.bin` (la aplicación) y `build/pruebas.bin` (las pruebas). La configuración muestra un aviso de CMake (`CMP0146`) que viene del archivo de configuración del OpenCV 4.14 con CUDA, no de este proyecto.

## Usar (modo eco)

```bash
./build/vision.bin                                   # webcam 0 (./build/vision.bin 1 para otra)
./build/vision.bin mi_video.mp4                      # archivo de vídeo
./build/vision.bin mi_video.mp4 --salida eco.avi     # además exporta el resultado (.avi = MJPG, .mp4 = mp4v)
./build/vision.bin mi_video.mp4 --sin-ventanas --salida eco.avi
./build/vision.bin --ayuda
```

La cámara debe estar **fija** (trípode o superficie estable): el fondo se conserva porque no cambia entre fotogramas. El modo eco no necesita capturar un fondo, así que funciona desde el primer fotograma.

Se abren tres ventanas: `Composicion` (resultado a 960 px de ancho; el vídeo exportado conserva su resolución), `Depuracion` (lo que aporta cada filtro, en el orden del pipeline) y `Controles` (solo barritas):

| Trackbar | Inicial | Para qué sirve |
|---|---|---|
| Efecto | 1 | 0 = vídeo original |
| Boceto | 1 | 0 = estela de los fotogramas originales, 1 = estela de bocetos |
| Capas | 5 | N: fotograma actual + N − 1 ecos (1 a 9) |
| Separacion | 2 | Δ: fotogramas entre una capa y la siguiente (1 a 10) |
| Peso actual | 20 | α (%): peso del fotograma actual; el resto se reparte por igual entre los ecos. Con 20 y 5 capas, todas pesan 1/5 |
| CLAHE | 20 | Filtro 1, ecualización local: límite de recorte × 10 (0 = apagado). Iguala el trazo en zonas oscuras |
| Mediana | 5 | Filtro 2: ventana impar (1 = apagado). Quita el ruido impulsivo |
| Bilateral | 9 | Filtro 3: diámetro de la ventana (0 = apagado). Suaviza texturas y respeta los contornos fuertes |
| Morfologia | 3 | Filtro 4: dilatación del trazo (1 = apagado). Grosor del lápiz |
| Kernel DoG | 11 | Filtro propio: tamaño k del kernel de bordes (3 a 31). Más grande = trazos más gruesos y más cálculo |
| Trazo | 1 | τ: respuesta mínima del kernel para dibujar. Súbalo si aparecen trazos de ruido |
| Color | 0 | % de color de la escena bajo el trazo (0 = papel blanco) |

| Tecla | Acción |
|---|---|
| ESC / `q` | Salir (cierra bien el vídeo de salida; Ctrl+C también) |
| `p` / espacio | Pausar |
| `g` | Guardar la composición como `captura_<n>.png` |
| `r` | Preset de referencia: 5 capas cada 2 fotogramas, pesos iguales de 1/5, sin boceto |

## Modo siluetas (experimental)

```bash
./build/vision.bin --modo siluetas
```

Es la versión del interciclo, sin cambios. Al arrancar con la cámara hay 3 segundos para salir del encuadre (se promedian 30 fotogramas de la escena vacía), y la tecla `f` recaptura el fondo. Sus barritas son Umbral, Kernel, Canny y Relleno (en `Depuracion`) y Estelas, Separacion, Intensidad, Borroso, Difuminado y Efecto (en `Composicion`). Falla cuando la cámara cambia la exposición o la piel se parece a la pared; el modo eco no tiene esos problemas porque no segmenta. Detalle en [docs/FUNDAMENTO_TECNICO.md](docs/FUNDAMENTO_TECNICO.md).

## Pruebas

```bash
cd build
ctest --output-on-failure        # 25 pruebas, no necesitan cámara, monitor ni internet
./pruebas.bin ./vision.bin       # tabla con esperado, observado y evidencia → pruebas_salida/reporte.md
```

T01–T16 prueban el modo siluetas y T17–T25 el modo eco. Resultado de la última ejecución: **25 de 25 pasan** con OpenCV 4.14 y con 5.0 (detalle en [docs/PRUEBAS.md](docs/PRUEBAS.md)).

## Demostración reproducible

Las pruebas T11–T13 y T25 generan un vídeo sintético (una persona esquemática que esquiva proyectiles virtuales), por ejemplo `build/pruebas_salida/T25/demo_entrada.avi`. Para verlo con la interfaz: `./build/vision.bin build/pruebas_salida/T25/demo_entrada.avi`.

## Estructura

```text
Proyecto-Interciclo-Estelas/
├── Principal.cpp      ← punto de entrada: argumentos, modos, ventanas, trackbars, teclas y exportación
├── EcoBoceto.hpp/.cpp ← modo eco: kernel DoG propio, 4 filtros, boceto y eco temporal (solo core e imgproc)
├── Utilidades.hpp/.cpp← modo siluetas: fondo, segmentación, historial de estelas y composición (interciclo)
├── CMakeLists.txt     ← compila vision.bin y pruebas.bin y registra las 25 pruebas en CTest
├── tests/Pruebas.cpp  ← pruebas automáticas con fotogramas sintéticos
├── docs/
│   ├── FUNDAMENTO_TECNICO.md    ← fórmulas y decisiones de los dos modos, limitaciones y mejoras
│   ├── CORRESPONDENCIA_CLASE.md ← qué viene de los ejemplos del docente y qué es extensión
│   └── PRUEBAS.md               ← entorno, comandos y resultados reales
└── resultados/        ← evidencias de las ejecuciones (imágenes, vídeos y registros)
```

## Origen del contenido

El código y la documentación se escribieron con asistencia de IA (Claude) a partir de la consigna del estudiante, la guía del proyecto integrador y los ejemplos del docente; la conversación del interciclo está respaldada en `../RESPALDO-CHAT-2026-11-05/`. La técnica de cada parte (ejemplo de clase o extensión) se detalla en [docs/CORRESPONDENCIA_CLASE.md](docs/CORRESPONDENCIA_CLASE.md). Los ejemplos originales del docente no se modificaron.
