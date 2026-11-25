# Estelas temporales con OpenCV — Proyecto integrador, Parte I

Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev.

El programa toma vídeo de una webcam o de un archivo y deja una **estela de las posiciones anteriores** del sujeto, inspirada en el efecto del vídeo "Descubriendo mis habilidades" de Fernanfloo. Tiene dos modos:

| Modo | Qué hace | Estado |
|---|---|---|
| `eco` (por defecto) | Eco temporal de fotogramas completos: suma ponderada de N capas separadas Δ fotogramas. Con **boceto** activado, cada fotograma se convierte antes en un dibujo a lápiz con 4 filtros y un kernel de bordes propio (DoG), al estilo de *Take on Me*. Corre en CPU (`cv::Mat`) o en GPU con OpenCL (`cv::UMat`), y el resultado se ve como **textura dinámica de un plano o un prisma 3D** en una ventana VTK (`cv::viz`) | Etapas 1 (efecto), 2 (pipeline dual y benchmark), 3 (vista 3D) y 4 (app Android con el mismo núcleo C++) del integrador |
| `siluetas` (experimental) | Versión del interciclo: recorta al sujeto restando un fondo de referencia y compone solo sus siluetas | Se conserva sin cambios |

![Original | preset de referencia (5 capas iguales) | eco con boceto](../figuras/resultados_etapa1_original_referencia_boceto_t100.png)

Vídeo de la demostración (original | referencia | boceto): [`resultados/etapa1_demo_eco.mp4`](../video/evidencias/etapa1_demo_eco.mp4).

![Vista 3D: el efecto como textura del prisma, en la ventana VTK real](../figuras/etapa3_captura_pantalla_prisma_intel.png)

La **app Android** (Eco Boceto, Etapa 4 y versión 1.3) procesa la cámara con el mismo `EcoBoceto` en C++, por JNI. Está validada en el emulador de Android 16 (31/31 pruebas instrumentadas, sin OpenCL) y en un teléfono físico Samsung Galaxy A56, donde corre en la CPU porque OpenCV no encontró un runtime OpenCL utilizable (sección [App Android](#app-android-etapa-4)).

## Requisitos

- Linux con `g++` (C++17), CMake ≥ 3.16 y OpenCV con los módulos `core`, `imgproc`, `imgcodecs`, `highgui` y `videoio`.
- **Versión principal: OpenCV 4.14** compilado según el tutorial del docente, en `~/vision-computador/librerias/opencv-4.14.0-cuda`. Si no existe esa carpeta, CMake usa el OpenCV del sistema; el proyecto también compila y pasa las pruebas con OpenCV 5.0.
- OpenCL (opcional): una GPU con driver OpenCL; en este equipo, la RTX 3060 Laptop con el driver de NVIDIA. Sin OpenCL el programa funciona igual y lo avisa: la ruta `cv::UMat` se ejecuta en la CPU.
- Vista 3D: el módulo `viz` de OpenCV, que necesita VTK; el OpenCV 4.14 del tutorial y el 5.0 del sistema lo traen (VTK 9.7). Sin `viz` el programa compila igual y usa la ventana 2D.
- Portátiles con dos GPU (Optimus, como este): la ventana VTK dibuja por defecto en la gráfica integrada. Para que la NVIDIA procese **y** dibuje, se antepone `__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia` al comando; con eso los FPS reales pasan de 25 a 72 ([docs/ETAPA3_VTK.md](../evidencias/docs/ETAPA3_VTK.md)).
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
./build/vision.bin mi_video.mp4 --opencl                  # empieza con el pipeline OpenCL (cv::UMat)
./build/vision.bin mi_video.mp4 --objeto prisma --giro 30 # vista 3D: prisma girando 30 grados/s (por defecto, plano)
./build/vision.bin mi_video.mp4 --2d                      # ventana 2D clásica en lugar de la vista 3D
./build/vision.bin mi_video.mp4 --sin-ventanas --salida-3d vista.avi   # vídeo de la vista 3D, sin abrir ventanas (EGL)
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin --opencl   # recomendado: todo en la NVIDIA
./build/vision.bin --ayuda
```

La cámara debe estar **fija** (trípode o superficie estable): el fondo se conserva porque no cambia entre fotogramas. El modo eco no necesita capturar un fondo, así que funciona desde el primer fotograma.

Se abren la **vista 3D** (`Vista 3D`, ventana VTK de 1280×720: la salida del efecto como textura del plano o del prisma, con las métricas abajo) y `Controles` (solo barritas). La ventana `Depuracion`, con lo que aporta cada filtro, se activa con su barrita. En la vista 3D, el ratón gira la cámara (botón izquierdo), acerca (rueda) y desplaza (botón central); `r` vuelve a encuadrar (tecla de VTK). Con `--2d` se ven, como antes, `Composicion` (960 px de ancho; el vídeo exportado conserva su resolución), `Depuracion` y `Controles`.

| Trackbar | Inicial | Para qué sirve |
|---|---|---|
| Objeto 3D | 0 | Vista 3D: 0 = plano (`viz::WImage3D`), 1 = prisma de seis caras (`viz::WMesh` con coordenadas de textura) |
| Giro | 0 | Vista 3D: grados por segundo del objeto alrededor de su eje vertical (0 a 90) |
| Depuracion | 0 | Vista 3D: 1 = mostrar la ventana 2D con las etapas del boceto (con OpenCL baja cinco imágenes más de la VRAM en cada fotograma) |
| OpenCL | 0 | 0 = pipeline CPU (`cv::Mat`), 1 = pipeline GPU (`cv::UMat` con OpenCL). Al cambiar, el eco empieza de nuevo |
| IPP | 1 | Solo CPU: 1 = OpenCV por defecto (usa IPP de Intel), 0 = sin IPP. El bilateral de IPP usa un solo hilo hasta 1280×720 (ver [docs/ETAPA2_OPENCL.md](../evidencias/docs/ETAPA2_OPENCL.md)) |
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
| Peso DoG | 10 | Peso g del kernel propio × 10 (1 a 50 = g de 0,1 a 5,0): h' = g·h. Con 10 el boceto es el original. Con g mayor la respuesta crece g veces: el trazo empieza en −E > τ/g y se oscurece antes |
| Trazo | 1 | τ: respuesta mínima del kernel para dibujar. Súbalo si aparecen trazos de ruido |
| Color | 0 | % de color de la escena bajo el trazo (0 = papel blanco) |

| Tecla | Acción |
|---|---|
| ESC / `q` | Salir (cierra bien el vídeo de salida; Ctrl+C también) |
| `p` / espacio | Pausar |
| `g` | Guardar la composición como `captura_<n>.png` (y, con la vista 3D, la vista como `captura3d_<n>.png`) |
| `r` | Preset de referencia: 5 capas cada 2 fotogramas, pesos iguales de 1/5, sin boceto |
| `b` | Comparación controlada CPU vs OpenCL con los últimos 10 fotogramas y los parámetros actuales: mide la CPU con IPP, sin IPP y OpenCL, uno tras otro (el vídeo se detiene unos segundos) y deja el resultado en pantalla |

Con la ventana VTK enfocada, la aplicación solo atiende espacio, `b`, `g` y ESC; las demás teclas son de VTK (`r` reencuadra, `j` guarda una captura, `q` cierra la ventana y termina). Las demás teclas de la tabla funcionan con `Controles` enfocada.

En la vista 3D (o en `Composicion`, con `--2d`) se ven, además del estado del eco:

- el pipeline activo y su tiempo por fotograma: en OpenCL, subida + núcleo + bajada, cada parte medida con `std::chrono` y `cv::ocl::finish()`;
- la RAM del proceso, el uso de CPU del proceso y, con `nvidia-smi`, el uso de la GPU, su estado de energía y la VRAM del proceso (se consulta una vez por segundo, en segundo plano);
- con la vista 3D, el tiempo de la escena (copia a la textura) y de la presentación (render de VTK), y los FPS reales del bucle completo (cámara + proceso + escena + pantalla), distintos de los FPS de proceso;
- un aviso si la Mediana pasa de 5, porque esa ventana no tiene versión OpenCL.

Al salir, la aplicación imprime la mediana de cada parte del tiempo (proceso, escena, presentación y bucle completo), la RAM pico y la memoria del proceso en la GPU. Los primeros 30 fotogramas no cuentan: incluyen la compilación de los kernels OpenCL. `--sin-pausa` quita la espera de 23 ms por fotograma, para medir los FPS máximos.

## Rendimiento: CPU (`cv::Mat`) frente a OpenCL (`cv::UMat`)

El efecto está escrito una sola vez (plantilla `EcoBocetoT<M>`) y se compila con `cv::Mat` para la CPU y con `cv::UMat` para la GPU. Con `cv::ocl::setUseOpenCL(true)`, OpenCV ejecuta cada función en OpenCL. Resultado en este portátil (i7-11370H y RTX 3060 Laptop, OpenCV 4.14), en ms por fotograma, con los valores por defecto y las transferencias incluidas:

| Resolución | CPU por defecto (IPP) | CPU sin IPP | OpenCL (subida + núcleo + bajada) | Speedup contra la CPU más rápida |
|---|---|---|---|---|
| 640×480 | 22,2 | 9,6 | 1,43 | 6,7× |
| 1280×720 | 64,2 | 25,7 | 2,99 | 8,6× |
| 1920×1080 | 71,1 | 58,9 | 6,22 | 9,5× |
| 1280×720, carga máxima (k = 31, d = 25) | 392,8 | 62,5 | 4,56 | 13,7× |

- La aplicación en modo OpenCL usa 272 MB de RAM y 146 MB de VRAM; en modo CPU, 104 MB de RAM y nada de la GPU.
- OpenCL no gana con la mediana de ventana ≥ 7 (OpenCV no tiene versión OpenCL) ni al ritmo de una cámara de 30 FPS, donde el driver baja la energía de la GPU.

Método, tablas completas, gráficas, evidencia de uso real de la GPU y limitaciones: [docs/ETAPA2_OPENCL.md](../evidencias/docs/ETAPA2_OPENCL.md).

```bash
VIDEO=~/vision-computador/librerias/src/opencv/samples/data/vtest.avi   # o cualquier vídeo, o 0 para la webcam
./build/vision.bin "$VIDEO" --benchmark resultados/etapa2/benchmark    # unos 10 min: benchmark.md, benchmark.csv, perfil_etapas.csv
nvidia-smi --query-gpu=pstate,utilization.gpu,clocks.sm,memory.used,pcie.link.gen.gpucurrent --format=csv -l 1   # en otra terminal, durante la demostración
```

## Modo siluetas (experimental)

```bash
./build/vision.bin --modo siluetas
```

Es la versión del interciclo, sin cambios. Al arrancar con la cámara hay 3 segundos para salir del encuadre (se promedian 30 fotogramas de la escena vacía), y la tecla `f` recaptura el fondo. Sus barritas son Umbral, Kernel, Canny y Relleno (en `Depuracion`) y Estelas, Separacion, Intensidad, Borroso, Difuminado y Efecto (en `Composicion`). Falla cuando la cámara cambia la exposición o la piel se parece a la pared; el modo eco no tiene esos problemas porque no segmenta. Detalle en [docs/FUNDAMENTO_TECNICO.md](../evidencias/docs/FUNDAMENTO_TECNICO.md).

## App Android (Etapa 4)

La carpeta `android/` es una app nativa (`1.3-eco-boceto`, `versionCode` 4, paquete `ups.giiata.estelas`):
- **Interfaz Eco Boceto (Java):** la cámara procesada ocupa la pantalla. Abajo están Original / Eco Boceto, la cantidad de estelas, el botón de cambio entre cámara trasera y frontal (con espejo en la frontal y recuperación ante fallos de cámara) y ↺ (preset validado); arriba, EN DIRECTO, FPS con el backend real (ajustable al ancho disponible), ayuda y ajustes. Las 4 vistas, el modo siluetas, todos los controles del escritorio (incluido el peso del kernel DoG), el interruptor OpenCL, el benchmark y las métricas completas están en el panel avanzado. Detalle, capturas y pruebas: [docs/APP_ECO_BOCETO.md](../evidencias/docs/APP_ECO_BOCETO.md).
- **Procesamiento:** ocurre en C++ por JNI. `EcoBoceto.cpp`, `Rendimiento.cpp` y `Utilidades.cpp` se compilan desde esta carpeta, sin copias.
- **OpenCL:** la app no lo supone. Si el teléfono no tiene un dispositivo OpenCL utilizable, usa la CPU y lo dice.

```bash
cd android
JAVA_HOME=~/aplicaciones/android-studio/jbr ./gradlew assembleDebug             # un APK por ABI en app/build/outputs/apk/debug/
~/Android/Sdk/platform-tools/adb install -r -g app/build/outputs/apk/debug/app-arm64-v8a-debug.apk   # teléfono ARM64
#   emulador: app-x86_64-debug.apk; con las dos ABI: app-universal-debug.apk
JAVA_HOME=~/aplicaciones/android-studio/jbr ./gradlew connectedDebugAndroidTest # 31/31 pruebas instrumentadas en el emulador
```

Antes hace falta `android/local.properties` con `sdk.dir` y `opencv.dir` (la carpeta `sdk` del OpenCV Android SDK 4.14). También hay que hacer en ese SDK el cambio a `proguard-android-optimize.txt` que indica el tutorial.

Estado actual:
- **Emulador** (Android 16, x86_64, sin OpenCL): validado (**31/31** pruebas instrumentadas).
- **Teléfono físico** (Samsung Galaxy A56, ARM64, solo CPU porque OpenCV 4.14 informa `haveOpenCL()=0`): validado con Eco Boceto 1.2 y 1.3 ([docs/APP_ECO_BOCETO.md](../evidencias/docs/APP_ECO_BOCETO.md), sección 14). La comparación CPU/OpenCL en un móvil sigue sin poderse medir en este dispositivo.

Versiones, arquitectura, métricas, capturas, diferencias con el escritorio y cumplimiento de la guía: [docs/ETAPA4_ANDROID.md](../evidencias/docs/ETAPA4_ANDROID.md) y [docs/APP_ECO_BOCETO.md](../evidencias/docs/APP_ECO_BOCETO.md).

![App Android en el emulador: vista de etapas del boceto](../figuras/emulador_03_etapas.png)

## Pruebas

```bash
cd build
ctest --output-on-failure        # 45 pruebas, no necesitan cámara, monitor ni internet
./pruebas.bin ./vision.bin       # tabla con esperado, observado y evidencia → pruebas_salida/reporte.md
```

T01–T16 prueban el modo siluetas, T17–T25 el modo eco y T26–T31 el pipeline dual: equivalencia CPU/OpenCL, distintos tamaños, cambios de parámetros en marcha, comportamiento sin OpenCL, memoria estable y la aplicación con `--opencl`. Sin OpenCL, T26 y T31 quedan omitidas y las demás prueban la ruta `cv::UMat` en CPU. T32–T39 prueban la vista 3D dibujando de verdad con VTK fuera de pantalla (EGL): render, textura, orden de los fotogramas, CPU/OpenCL, memoria, poses y proyección pinhole, cierre y vídeo de archivo. T40–T44 prueban la capa nativa de la app Android (`ProcesadorAndroid`, compilada en el escritorio): misma salida que el núcleo, parámetros, historial, OpenCL con y sin dispositivo, errores, giro, crear y liberar sin fugas, y el benchmark de la app. T45 prueba el peso del kernel DoG. Resultado de la última ejecución: **45 de 45 pasan** con OpenCV 4.14 y con 5.0, sin errores de ASan + UBSan. Además pasan las **31/31 pruebas instrumentadas en Android** en el emulador (11/11 en las Etapas 5–6, 17/17 y 22/22 en Eco Boceto 1.2, 27/27 y 31/31 en Eco Boceto 1.3). El detalle está en [docs/PRUEBAS.md](../evidencias/docs/PRUEBAS.md).

Con ASan, el driver de NVIDIA necesita `ASAN_OPTIONS=protect_shadow_gap=0` para que OpenCL arranque, y deja 183 bytes sin liberar al iniciarse, que se suprimen solo para su biblioteca: `echo leak:libnvidia-opencl.so > /tmp/lsan.supp` y luego `LSAN_OPTIONS=suppressions=/tmp/lsan.supp ctest`.

## Demostración reproducible

Las pruebas T11–T13 y T25 generan un vídeo sintético (una persona esquemática que esquiva proyectiles virtuales), por ejemplo `build/pruebas_salida/T25/demo_entrada.avi`. Para verlo con la interfaz: `./build/vision.bin build/pruebas_salida/T25/demo_entrada.avi`.

## Estructura

```text
Proyecto-Interciclo-Estelas/
├── Principal.cpp      ← punto de entrada: argumentos, modos, ventanas, trackbars, teclas y exportación
├── EcoBoceto.hpp/.cpp ← modo eco: kernel DoG propio, 4 filtros, boceto y eco temporal; una sola plantilla para Mat (CPU) y UMat (OpenCL)
├── Rendimiento.hpp/.cpp ← Etapa 2: medición de cada pipeline, comparación CPU/OpenCL, RAM/VRAM y benchmark (--benchmark)
├── Vista3D.hpp/.cpp   ← Etapa 3: geometría (caras, poses, pinhole) y ventana cv::viz con la textura dinámica
├── Utilidades.hpp/.cpp← modo siluetas: fondo, segmentación, historial de estelas y composición (interciclo)
├── CMakeLists.txt     ← compila vision.bin y pruebas.bin y registra las 45 pruebas en CTest
├── tests/Pruebas.cpp  ← pruebas automáticas con fotogramas sintéticos
├── android/           ← Etapa 4: app Android (Gradle 9.6, AGP 9.5, NDK 30, OpenCV Android SDK 4.14)
│   ├── app/src/main/cpp/          ← ProcesadorAndroid (capa nativa sin JNI), native-lib.cpp (puente JNI), CMakeLists.txt
│   ├── app/src/main/java/...      ← MainActivity (interfaz), Procesador (métodos native), VistaCamara (Camera2)
│   └── app/src/androidTest/...    ← pruebas instrumentadas: JNI y ciclo de vida
├── docs/
│   ├── FUNDAMENTO_TECNICO.md    ← fórmulas y decisiones de los dos modos, limitaciones y mejoras
│   ├── CORRESPONDENCIA_CLASE.md ← qué viene de los ejemplos del docente y qué es extensión
│   ├── ETAPA2_OPENCL.md         ← informe de la Etapa 2: método, tablas CPU vs OpenCL, evidencia de GPU y limitaciones
│   ├── graficas_etapa2.py       ← genera las gráficas de resultados/etapa2/ a partir de las mediciones
│   ├── ETAPA3_VTK.md            ← informe de la Etapa 3: arquitectura, matemática 3D, capturas, FPS con y sin VTK
│   ├── graficas_etapa3.py       ← genera la gráfica de latencia de resultados/etapa3/
│   ├── ETAPA4_ANDROID.md        ← informe de la Etapa 4: versiones, arquitectura JNI/C++, OpenCL, métricas, pruebas, guía
│   ├── graficas_etapa4.py       ← grafica un registro_*.csv de la app (FPS, ms y estado térmico en el tiempo)
│   └── PRUEBAS.md               ← entorno, comandos y resultados reales
└── resultados/        ← evidencias de las ejecuciones (etapa2/ = benchmark, etapa3/ = vista 3D, etapa4/ = Android)
```

## Origen del contenido

El código y la documentación se escribieron con asistencia de IA (Claude) a partir de la consigna del estudiante, la guía del proyecto integrador y los ejemplos del docente; la conversación del interciclo está respaldada en `../RESPALDO-CHAT-2026-11-05/`. La técnica de cada parte (ejemplo de clase o extensión) se detalla en [docs/CORRESPONDENCIA_CLASE.md](../evidencias/docs/CORRESPONDENCIA_CLASE.md). Los ejemplos originales del docente no se modificaron.
