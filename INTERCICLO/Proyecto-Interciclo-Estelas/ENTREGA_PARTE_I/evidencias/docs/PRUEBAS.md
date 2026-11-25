# Pruebas y resultados

> Volver al [README](../../codigo/README.md) · Fundamento: [FUNDAMENTO_TECNICO.md](FUNDAMENTO_TECNICO.md) · Correspondencia: [CORRESPONDENCIA_CLASE.md](CORRESPONDENCIA_CLASE.md)

Todos los resultados de este documento salen de comandos ejecutados en el equipo descrito. Secciones:

- A: Etapa 5 del proyecto integrador (cierre de la Parte I: tres mejoras y entrega).
- B: Etapa 4 (app Android con JNI); la B.6 tiene el teléfono físico del 24 de noviembre de 2026.
- C: Etapa 3 (vista 3D con VTK).
- D: Etapa 2 (pipeline dual CPU / OpenCL).
- E: Etapa 1 (las tres del 21 de noviembre de 2026).
- F: interciclo (5 de noviembre).

Los registros de [`resultados/`](../resultados) (`compilacion.txt`, `ctest.txt`, `salida_pruebas.txt` y `reporte_pruebas.md`) son de la última ejecución, la de la sección A. Las mediciones de rendimiento están en [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md), [ETAPA3_VTK.md](ETAPA3_VTK.md) y [ETAPA4_ANDROID.md](ETAPA4_ANDROID.md).

## A. Etapa 5 del integrador: cierre de la Parte I (21 de noviembre de 2026)

Rama `feat/integrador-etapa5-entrega-parte1`, a partir del commit `4ea4a13` de la Etapa 4. Tres mejoras autorizadas; el resto del algoritmo no cambió.

| Mejora | Cambio | Prueba |
|---|---|---|
| Peso del kernel DoG | `ParametrosEco::pesoDoG` (g × 10, de 1 a 50) y `kernelDoG(k, g)`; barrita «Peso DoG» en el escritorio y deslizador en Android (parámetro JNI 17) | **T45** (nueva): con g = 1, kernel y respuesta idénticos a la fórmula anterior (diferencia 0); con g = 2, respuesta exactamente el doble; trazo creciente con el peso (14 285 / 16 431 / 18 585 píxeles con g = 0,5 / 1 / 2); normalización a 1..50. **T41** y la prueba instrumentada `normalizaParametrosFueraDeRango` revisan el valor por defecto 10 y el máximo 50. `pesoDelKernelDoGOscureceElTrazo`: la tinta media sube de 4,30 a 4,93 con g = 3 |
| % de CPU en Android | `Process.getElapsedCpuTime()` (CPU de todos los hilos del proceso) entre el tiempo real de cada ventana de 1 s, en % de un núcleo y en % del total; columnas `cpu_nucleo_pct`, `cpu_total_pct` y `nucleos` en el registro | `porcentajeDeCpuDeUnNucleoYDelTotal` (aritmética: 1500 ms en 1000 ms = 150 % de un núcleo = 18,75 % de 8). `pausaReanudaGiraRecreaYCierra`: la medición real es mayor que 0 y no pasa de 100 % × núcleos. En el emulador: mediana de 120 % de un núcleo = 30 % de los 4 vCPU |
| APK por ABI | `splits.abi`: `app-arm64-v8a-debug.apk` (27,7 MB, teléfono), `app-x86_64-debug.apk` (63,5 MB, emulador) y `app-universal-debug.apk` (90,0 MB, el de antes); se excluyen del empaquetado armeabi-v7a y x86 del SDK de OpenCV, que no tienen la librería propia | Contenido de cada APK revisado con `unzip -l` (`resultados/etapa5/apk_por_abi.txt`); el emulador instala el x86_64 (`primaryCpuAbi=x86_64`). Hace falta una compilación limpia: el empaquetado incremental dejaba huecos en el APK |

**Resultados** (todos con el código final):

| Conjunto | Resultado |
|---|---|
| Escritorio, OpenCV 4.14, compilación desde cero | 0 avisos; **45 de 45** (`resultados/compilacion.txt`, `ctest.txt`, `salida_pruebas.txt`, `reporte_pruebas.md`) |
| Escritorio, OpenCV 5.0 | 0 avisos; **45 de 45** |
| ASan + UBSan (OpenCV 4.14) | T21–T25, T40–T42, T44 y T45 sin errores; T43 con `quarantine_size_mb=0`, como en la Etapa 4 |
| Android, emulador `estelas_api36` (Android 16, x86_64), app 1.1-etapa5 | **11 de 11** instrumentadas: las 9 de la Etapa 4 y 2 nuevas (`resultados/etapa5/emulador/pruebas_instrumentadas_android16.xml`, `logcat_pruebas.txt`) |
| App en el emulador, 149 s en vivo | 21,9 FPS, nativo 28,0 ms, extremo a extremo 44,2 ms, RAM 240 MB, CPU 120 % de un núcleo; capturas del control de peso (`resultados/etapa5/emulador/`) |
| Teléfono físico | **Medido el 24 de noviembre de 2026** en un Samsung Galaxy A56, solo en la CPU (el 21 de noviembre no hubo ninguno conectado): sección B.6 |

## B. Etapa 4 del integrador: app Android con JNI (21 de noviembre de 2026)

Rama `feat/integrador-etapa4-android`, a partir del commit `40d8008` de la Etapa 3. La app, su arquitectura y sus métricas están en [ETAPA4_ANDROID.md](ETAPA4_ANDROID.md).

**Durante esta etapa no hubo teléfono físico conectado** (`adb devices` vacío y `lsusb` sin dispositivo Android): lo validado en ella es en un emulador. El 24 de noviembre de 2026 la app se probó en un Samsung Galaxy A56 (sección B.6).

### B.1 Entorno

- **Escritorio:** el de la sección D.1.
- **Herramientas de Android:** las de la sección 2 de [ETAPA4_ANDROID.md](ETAPA4_ANDROID.md): Android Studio Rabbit 2, Gradle 9.6.0, AGP 9.5.2, NDK 30.0.16248370, CMake 3.22.1 y OpenCV Android SDK 4.14.0.
- **Emulador:** AVD `estelas_api36`, con Android 16 (API 36) x86_64, 4 vCPU por KVM sobre el i7-11370H, 4 GB, cámara trasera emulada y **sin OpenCL** (no existe `/vendor/lib64/libOpenCL*`). Detalle en `resultados/etapa4/emulador/dispositivo.txt`.

### B.2 Comandos ejecutados

```bash
rm -rf build && cmake -S . -B build && cmake --build build -j8   # 0 avisos (resultados/compilacion.txt)
cd build && ctest -j4                                            # 44/44 (resultados/ctest.txt)
./pruebas.bin ./vision.bin                                       # 44 pasan (resultados/salida_pruebas.txt y reporte_pruebas.md)
# En carpetas temporales fuera del proyecto:
cmake -S . -B <tmp>/build-cv5 -DOpenCV_DIR=/usr/lib/cmake/opencv5 && cmake --build <tmp>/build-cv5 && ctest   # 44/44
cmake -S . -B <tmp>/build-asan -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined"
ASAN_OPTIONS=protect_shadow_gap=0 LSAN_OPTIONS=suppressions=<tmp>/lsan.supp ctest -R "T4[0-24]"           # 4/4
ASAN_OPTIONS=protect_shadow_gap=0:quarantine_size_mb=0 LSAN_OPTIONS=suppressions=<tmp>/lsan.supp ctest -R T43  # 1/1
# Android, en la carpeta android/ y con el emulador encendido:
./gradlew assembleDebug connectedDebugAndroidTest   # 9/9 (resultados/etapa4/gradle_pruebas_instrumentadas.txt)
```

### B.3 Resultados de la capa nativa en el escritorio (T40–T44)

`ProcesadorAndroid.cpp` (la capa nativa de la app) no depende de JNI: el escritorio la compila y la prueba con fotogramas sintéticos.

| ID | Caso | Esperado | Observado | Resultado |
|---|---|---|---|---|
| T40 | Misma salida que el núcleo | 40 fotogramas 640×480 en RGBA, como los entrega la cámara de Android: salida idéntica a `EcoBoceto` con el mismo BGR, en RGBA del mismo tamaño. La vista Original es exacta y las 4 vistas miden 640×480 | Diferencia máxima 0; RGBA 640×480; Original 0; vistas 640×480 | **PASA** |
| T41 | Parámetros e historial | Los valores por defecto coinciden con el escritorio. Un arreglo de otro tamaño lanza excepción. Lo que sale del rango se normaliza. Con N = 9 y Δ = 10, el búfer queda en 81 y hay 30 recientes. Cambiar a OpenCL reinicia el eco. En siluetas, la calibración avanza y «Recapturar fondo» la reinicia | k 12 → 13, mediana 100 → 15, capas −3 → 1, peso 500 → 100, vista 9 → 3; búfer 81; 30 recientes; reinicio sí; calibración 120 → 115 → 119 | **PASA** |
| T42 | OpenCL con y sin dispositivo | **Con la RTX:** OpenCL activo en 20 de 20, subida y bajada medidas, diferencia media ≤ 0,5 (criterio de T28). **En un proceso con `OPENCV_OPENCL_DEVICE=disabled`:** 0 de 20 con OpenCL y salida idéntica a la CPU | **Con la RTX:** 20 de 20; máxima 11 y media 0,0070; subida 1,59 y bajada 1,21 ms. **Sin dispositivo:** código 0, «no disponible», 0 de 20, diferencia 0 | **PASA** |
| T43 | Errores, giro y fugas | Fotograma vacío, BGR o gris: excepción controlada. El giro de 640×480 a 480×640 reinicia el eco. 30 ciclos de crear, procesar y liberar, alternando CPU y OpenCL: la RAM crece ≤ 16 MB | 3 de 3 excepciones; búfer de 9 a 1 y salida 480×640; RAM 511,8 → 511,8 MB | **PASA** |
| T44 | Benchmark de la app | `benchmarkAndroid` escribe md y csv con 640×480, 1280×720 y ritmo de cámara, el perfil, la equivalencia y sus imágenes | 6 de 6 filas (CPU y OpenCL); secciones completas; 3 imágenes | **PASA** |

T01–T39 siguen pasando con las mismas cifras funcionales de las secciones C a F. **Resumen: 44 pasan, 0 fallan, 0 omitidas** con OpenCV 4.14, y también 44 de 44 con OpenCV 5.0.

### B.4 Pruebas instrumentadas en Android (emulador)

`connectedDebugAndroidTest` instala la app y las pruebas en el emulador, y las ejecuta sobre el Android real de la imagen (ART, JNI y la cámara virtual). Resultado: **9 pasan, 0 fallan**.

Evidencia en `resultados/etapa4/emulador/`:
- `pruebas_instrumentadas_android16.xml`;
- `logcat_estelas.txt`, con la línea de OpenCL y los errores que las pruebas provocan a propósito.

Qué comprueba cada una:

| Prueba | Qué comprueba |
|---|---|
| `crearYLiberar` | Crear, leer los parámetros por defecto, liberar dos veces y usar después de liberar (`IllegalStateException`) |
| `devuelveRgbaDelMismoTamanoYVistaOriginalExacta` | Salida RGBA del mismo tamaño en las 4 vistas; Original y efecto apagado devuelven la entrada exacta |
| `conservaElHistorialTemporal` | Con 2 capas, Δ = 1 y 50 %: el cuadrado anterior y el actual valen ≈ 158, el fondo 60 |
| `normalizaParametrosFueraDeRango` | El kernel queda impar y la mediana, las capas, el peso y la vista dentro de su rango |
| `rechazaEntradasInvalidasSinCerrarLaApp` | Parámetros de otro tamaño o nulos, `Mat` gris o vacía, dirección nula y procesador 0: excepciones de Java, y la app sigue funcionando |
| `openCLSiHayDispositivoYCpuSiNo` | En el emulador, `haveOpenCL()=0`: con OpenCL pedido, 12 de 12 fotogramas con `T_OPENCL = 0` y salida idéntica a la CPU (diferencia máxima 0,0) |
| `modoSiluetasCalibraYProcesa` | Modo siluetas por JNI |
| `benchmarkConFotogramasYSinEllos` | Sin fotogramas avisa con una excepción; con 10 escribe `benchmark_android.md` y `.csv` |
| `CicloDeVidaTest.pausaReanudaGiraRecreaYCierra` | Con la cámara virtual, en orden: procesa; en pausa no procesa nada (1,5 s); reanuda; al girar a vertical y volver no recrea la actividad y el fotograma pasa a 480×640 y vuelve a 640×480; al recrearla conserva los parámetros; cierra |

### B.5 Verificaciones adicionales

| Verificación | Resultado |
|---|---|
| OpenCV 5.0 | 0 avisos; 44 de 44 |
| ASan + UBSan (OpenCV 4.14) | T40–T42 y T44 pasan sin errores de memoria ni comportamiento indefinido. T43 pasa con `quarantine_size_mb=0`. Con la cuarentena por defecto la RAM sube 25,5 MB, porque ASan retiene la memoria liberada, no por una fuga: LeakSanitizer solo informa los 183 bytes conocidos del driver NVIDIA. Sin cuarentena sube 2,5 MB |
| APK de depuración | Compila sin avisos de C++ (`-Wall -Wextra`). `libestelas.so` depende de `libopencv_java4.so`, exporta 9 funciones JNI, está alineada a 16 KB y no contiene rutas de este equipo (`resultados/etapa4/apk_contenido.txt`) |
| App en el emulador | Capturas de las 4 vistas, del modo siluetas, del giro y del benchmark; registro por segundo de 7,5 minutos; benchmark desde el botón ([ETAPA4_ANDROID.md](ETAPA4_ANDROID.md), secciones 6 y 9) |

### B.6 Eco Boceto 1.2 y 1.3: emulador y teléfono físico Samsung Galaxy A56 (24 de noviembre de 2026)

Pruebas instrumentadas en el emulador Android 16 x86_64 (dos cámaras virtuales, sin OpenCL) y validación física por depuración USB instalando únicamente Eco Boceto. El permiso de cámara lo concedió el estudiante. Detalle en [APP_ECO_BOCETO.md](APP_ECO_BOCETO.md), [`telefono_fisico/README.md`](../resultados/app_eco_boceto/telefono_fisico/README.md) (1.2) y [`telefono_fisico_1.3/README.md`](../resultados/app_eco_boceto/telefono_fisico_1.3/README.md) (1.3).

| Qué | Resultado |
|---|---|
| Pruebas instrumentadas en el emulador (1.2 → 1.3 final) | **17/17** en la primera versión de la 1.2, **22/22** al cerrar la 1.2 (`resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16.xml`), **27/27** en la 1.3 inicial y **31/31** en la 1.3 final (`ProcesadorTest` 9, `CicloDeVidaTest` 2, `InterfazTest` 11, `EfectoEnMovimientoTest` 1 y `CambioDeCamaraTest` 8; evidencia en `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml`). En la primera ejecución de la 1.3 final se obtuvo **30/31** por una condición de carrera en `atrasCierraInformePanelYAyudaAntesDeSalir` (Android descartó la pulsación de Atrás mientras se cerraba el diálogo de ayuda sin ventana con foco); se corrigió la prueba esperando a que la actividad recupere el foco y la segunda ejecución obtuvo **31/31** |
| Equipo físico | SM-A566E (Galaxy A56): Android 17 (SDK 37), arm64-v8a, Exynos 1580 y GPU Xclipse 540 |
| Cámara real (1.2) | Funcionan la instalación, el permiso, la cámara en tiempo real, EN DIRECTO, Original / Eco Boceto, las estelas de 0 a 8, ↺, el panel avanzado, la ayuda y Atrás |
| OpenCL del fabricante | El fabricante publica `libOpenCL.so` y la app la declara, pero OpenCV 4.14 informa `haveOpenCL()=0`: no hay un runtime OpenCL utilizable. La app usa la CPU y lo indica |
| Tiempos en el SoC, solo CPU (1.2) | Benchmark de la app: 18,45 ms a 640×480 (p95 18,99; 54 FPS), 51,73 ms a 1280×720 (p95 54,03; 19,6 FPS) y 21,45 ms a 640×480 a ritmo de 30 FPS (p95 24,29). En vivo, 13,4 min a 480×640 (medianas): 29,7 FPS en pantalla, 21,0 ms nativo, 32,7 ms de extremo a extremo, RAM 271 MB (máximo 299) y CPU del proceso 264 % de un núcleo, de 8 |
| Cámaras de la 1.3 inicial, en vertical a 480×640 (medianas) | Trasera: 29,4 FPS, 20,1 ms nativo, 29,9 ms de extremo a extremo, 241 MB y 225 % de CPU. Frontal: 23,8 FPS, 22,8 ms, 33,0 ms, 232 MB y 203 %. Hubo 15 cambios y se descartan los 3 s posteriores a cada uno (`registro_20261124_191811.csv`). 10 cambios seguidos: EN DIRECTO 10 de 10; memoria PSS de 210,4 a 202,5 MB (no se acumula); 0 cierres; RAM entre 211 y 264 MB. La causa de los menos FPS de la frontal no está medida |
| APK 1.3 final en el A56 (`78abac0d…12f0fc6d`, 155 s, 640×480 en horizontal) | Trasera: 24,1 FPS, 22,2 ms nativo, 31,6 ms de extremo a extremo y 231 MB de RAM. Frontal: 23,8 FPS, 24,7 ms nativo, 34,4 ms de extremo a extremo y 240 MB de RAM. 4 cambios manuales confirmados en `registro_20261124_195314.csv`, sin recuperaciones automáticas falsas; EN DIRECTO volvió aproximadamente a los 2,4 s; barra superior entera en horizontal (`uiautomator`). **No se compara directamente** con la 1.3 inicial ni con la 1.2 porque cambian la orientación, la iluminación y la escena |
| Estado térmico informado por Android | 1.2: máximo «leve» en 13,4 min (batería 31,4 → 33,7 °C). 1.3 inicial y 1.3 final: «ninguno» |
| Verificación visual del estudiante (1.3 inicial) | Efecto espejo correcto en la frontal, estelas siguiendo sus movimientos con ambas cámaras, orientación vertical y horizontal, y visibilidad y funcionamiento del ícono de ajustes: comprobado personalmente a simple vista con la 1.3 previa a las últimas correcciones, sin grabaciones ni capturas de su imagen (no es prueba instrumentada) |

**Sigue pendiente:**
- la inspección visual en vertical del APK 1.3 final en el Galaxy A56 (en esa compilación se comprobó la barra horizontal en el teléfono y ambas orientaciones en el emulador);
- el OpenCL del fabricante y qué etapas caen a la CPU con OpenCL: en el A56 no se puede medir, hace falta un teléfono que exponga OpenCL;
- las pruebas instrumentadas en arm64: en el teléfono solo se instaló Eco Boceto;
- una avería real de cámara: la recuperación se probó en el emulador, simulando la avería;
- otro modelo de teléfono: solo se probó uno.

El procedimiento está en la sección 10.5 de [ETAPA4_ANDROID.md](ETAPA4_ANDROID.md).

### B.7 Hallazgos durante la etapa

1. **AGP 9 rechaza `proguard-android.txt`** en el `build.gradle` del OpenCV SDK. El proyecto no se configura hasta hacer el cambio a `proguard-android-optimize.txt`, el mismo paso del tutorial.
2. **`find_package(OpenCV)` sin componentes enlaza los módulos estáticos** del SDK de Android. Como `OpenCVLoader` además carga `libopencv_java4.so`, el proceso tendría dos copias de OpenCV, cada una con su estado OpenCL. Se enlaza el componente compartido `opencv_java`, como en los ejemplos oficiales.
3. **`cv::ocl::setUseOpenCL` vale para un solo hilo,** y la cámara entrega los fotogramas en su propio hilo. Por eso se fija en cada fotograma, y la etiqueta OpenCL se decide con `useOpenCL()` después de procesar.
4. **Los mensajes de `CV_Assert` metían rutas absolutas de este equipo en el APK.** Se corrigió con `-ffile-prefix-map`.
5. **El panel de controles tapaba media vista «Original | Estelas».** Ahora la cámara y el panel van lado a lado en horizontal y uno sobre otro en vertical.
6. **El aviso de calibración de siluetas quedaba bajo las métricas.** Ahora va a media altura y con contorno.
7. **Con ASan, la cuarentena hace crecer la RAM** en las pruebas de crear y liberar. Se comprobó repitiendo con `quarantine_size_mb=0`.

## C. Etapa 3 del integrador: vista 3D con VTK (21 de noviembre de 2026)

Rama `feat/integrador-etapa3-vtk`, a partir del commit `89326a3` de la Etapa 2. Compilación desde cero con OpenCV 4.14 (VTK 9.7.1) y comprobaciones aparte con OpenCV 5.0 y con ASan + UBSan. El rendimiento con y sin VTK está en [ETAPA3_VTK.md](ETAPA3_VTK.md).

### C.1 Entorno

El de la sección D.1. Detalles relevantes para el render:

- la ventana VTK dibuja por defecto en la Intel Iris Xe (GLX por XWayland, sesión Wayland de KDE);
- con PRIME dibuja en la RTX 3060;
- fuera de pantalla, con EGL, también dibuja en la RTX;
- la pantalla es de 1920×1080 a 144 Hz.

### C.2 Comandos ejecutados

```bash
rm -rf build && cmake -S . -B build && cmake --build build -j8   # 0 avisos (resultados/compilacion.txt)
cd build && ctest -j4                                            # 39/39 (resultados/ctest.txt)
./pruebas.bin ./vision.bin                                       # resultados/salida_pruebas.txt y reporte_pruebas.md
# En carpetas temporales fuera del proyecto:
cmake -S . -B <tmp>/build-cv5 -DOpenCV_DIR=/usr/lib/cmake/opencv5 && cmake --build <tmp>/build-cv5 && ctest   # 39/39
printf "leak:libnvidia-opencl.so\nleak:libnvidia-glsi.so\nleak:libdbus-1.so\n" > <tmp>/lsan.supp
ASAN_OPTIONS=protect_shadow_gap=0 LSAN_OPTIONS=suppressions=<tmp>/lsan.supp ctest -j4 -E "T3[2-9]"   # T01-T31
ASAN_OPTIONS=protect_shadow_gap=0:detect_leaks=0 ctest -j4 -R "T3[2-9]"                            # T32-T39
```

La medición en la pantalla real (13 corridas, con ventanas en el escritorio) está en [`resultados/etapa3/app_pantalla.txt`](../resultados/etapa3/app_pantalla.txt).

### C.3 Resultados de las pruebas de la vista 3D (T32–T39)

Las ocho pruebas dibujan de verdad con VTK, fuera de pantalla (EGL), sin abrir ventanas. Si la sesión no puede dibujar, quedan omitidas y dicen por qué.

| ID | Caso | Esperado | Observado | Resultado |
|---|---|---|---|---|
| T32 | Módulo `viz` y render real | Una ventana VTK fuera de pantalla de 640×480 dibuja el plano: textura blanca en el centro y fondo (25, 25, 25) en la esquina | VTK 9.7.1; captura 640×480; centro (255, 255, 255); esquina (25, 25, 25) | **PASA** |
| T33 | Textura completa y derecha | El centro de cada cuadrante de colores, proyectado con el modelo pinhole (K y pose de la cámara de VTK), cae sobre su color (±2) | Rojo, verde, azul y blanco exactos en (248, 186), (393, 186), (248, 295) y (393, 295); 4/4 | **PASA** |
| T34 | Actualización dinámica en orden | 120 fotogramas cuyo color codifica su número (40 en el plano, 40 en el prisma, 40 en el plano): el color de la captura es el del fotograma recién enviado | 0 fotogramas con otro color | **PASA** |
| T35 | Integración CPU / OpenCL | La aplicación exporta la vista 3D con CPU y con `--opencl`: 170 fotogramas cada una y diferencia media ≤ 3 | Códigos 0 / 0; 170 comparados; diferencia media 0,00 | **PASA** |
| T36 | Uso prolongado | 600 fotogramas del prisma girando (malla nueva en cada uno): RAM y memoria en la GPU crecen ≤ 16 MB entre el fotograma 300 y el 600 | RAM 482,2 → 482,2 MB; GPU 163 → 163 MB | **PASA** |
| T37 | Poses y proyección | R ortonormal, det +1 y z hacia adentro en las 6 caras; 8 vértices; R_y(90°); `poseCamara` = `viz::makeCameraPose`; esquinas proyectadas a ≤ 3 px de las del render en 3 vistas | 0 fallos; 8/8; diferencia 0; 1,81 / 2,45 / 1,94 px | **PASA** |
| T38 | Cierre seguro | 10 veces crear, usar y destruir la vista: sin capturas vacías; RAM y GPU crecen ≤ 16 MB entre la vuelta 3 y la 10 | 0 vacías; RAM 481,3 → 481,3 MB; GPU 118 → 118 MB | **PASA** |
| T39 | Vídeo de archivo, sin webcam | La aplicación (`--sin-ventanas --objeto prisma --giro 30 --salida-3d`) exporta 170 fotogramas de 1280×720, con el objeto visible y la escena cambiando | Código 0; 170 procesados y 170 exportados de 1280×720; objeto en 170/170; cambio 14,5 | **PASA** |

T01–T31 siguen pasando con las mismas cifras funcionales de las secciones D a F. Solo cambian las mediciones de tiempo y memoria: T11 tardó 4,77 s; aislada dio 4,72 y luego 3,25 s, que es variación de una medición de reloj de extremo a extremo. **Resumen: 39 pasan, 0 fallan, 0 omitidas** con OpenCV 4.14, y también 39/39 con OpenCV 5.0.

### C.4 Verificaciones adicionales

| Verificación | Resultado |
|---|---|
| OpenCV 5.0 (también trae `viz`) | 0 avisos; 39/39; T37 con los mismos errores de proyección; `poseCamara` frente a `makeCameraPose`: 1,1e-16 |
| ASan + UBSan (OpenCV 4.14) | T01–T31 pasan con las supresiones del driver. T32–T39 pasan sin ningún error de memoria ni comportamiento indefinido; quedan reservas sin liberar solo en bibliotecas del sistema: `libdbus-1` y `libnvidia-glsi` (suprimidas) y 366 bytes de un módulo del driver ya descargado al salir, iguales con 1 fotograma, con 600 y con 10 ventanas |
| Pantalla real: aplicación con ventanas (OpenCV 4.14, GTK3 + VTK por XWayland) | 13 corridas con código 0: sin ventanas, 2D y VTK; plano y prisma; CPU y OpenCL; Intel y NVIDIA (PRIME); con y sin vsync; exportando la ventana. Tiempos y memoria en [ETAPA3_VTK.md](ETAPA3_VTK.md), sección 6 |
| Capturas de la ventana real | `resultados/etapa3/captura_pantalla_*.png` y `vista3d_prisma_pantalla.mp4` |

### C.5 Hallazgos durante la etapa

Descritos en la sección 9 de [ETAPA3_VTK.md](ETAPA3_VTK.md):
1. El paquete CMake de VTK falla con CMake 4.
2. La convención del eje y de `makeCameraPose` dejaba la imagen girada.
3. Los planos de recorte cortaban el prisma y el plano al girar; el plano lo detectó T37.
4. `WMesh` dibuja tiras de triángulos.
5. OpenCV 5.0 movió las funciones de contornos.
6. La memoria del contexto gráfico no aparecía en `nvidia-smi`.

En rendimiento, el hallazgo principal es Optimus: sin PRIME, VTK dibuja en la Intel y la NVIDIA baja de energía.

### C.6 Pendiente de validar

- El giro, el acercamiento y el desplazamiento con el ratón, y las teclas en la ventana VTK: requieren manos en el escritorio.
- La webcam: no estaba conectada.

## D. Etapa 2 del integrador: pipeline dual CPU / OpenCL (21 de noviembre de 2026)

Rama `feat/integrador-etapa2-opencl-benchmark`, a partir del commit `7d52b3e` de la Etapa 1. Compilación desde cero con OpenCV 4.14 y comprobaciones aparte con OpenCV 5.0 y con ASan + UBSan.

### D.1 Entorno

El de la sección E.1, más la GPU NVIDIA GeForce RTX 3060 Laptop: driver 620.70.06, OpenCL 3.0 CUDA, enlace PCIe 4.0 ×4. Detalle en [`resultados/etapa2/entorno.txt`](../resultados/etapa2/entorno.txt) y en la sección 2 de [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md).

### D.2 Comandos ejecutados

```bash
rm -rf build && cmake -S . -B build && cmake --build build -j8   # OpenCV 4.14; 0 avisos del proyecto (resultados/compilacion.txt)
cd build && ctest -j4                                            # 31/31 (resultados/ctest.txt)
./pruebas.bin ./vision.bin                                       # tabla completa (resultados/salida_pruebas.txt y reporte_pruebas.md)
# En carpetas temporales fuera del proyecto:
cmake -S . -B <tmp>/build-cv5 -DOpenCV_DIR=/usr/lib/cmake/opencv5 && cmake --build <tmp>/build-cv5 && ctest   # 31/31
cmake -S . -B <tmp>/build-asan -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
echo "leak:libnvidia-opencl.so" > <tmp>/lsan.supp
ASAN_OPTIONS=protect_shadow_gap=0 LSAN_OPTIONS=suppressions=<tmp>/lsan.supp \
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 ctest -j4                                                   # 31/31
```

### D.3 Resultados de las pruebas del pipeline dual (T26–T31)

Los fotogramas salen de la escena de demostración (la persona esquemática, 640×360), reescalados a cada tamaño. Sin OpenCL, T26 y T31 quedan omitidas (código 77) y T27–T30 prueban la ruta `cv::UMat` en la CPU.

| ID | Caso | Esperado | Observado | Resultado |
|---|---|---|---|---|
| T26 | Equivalencia CPU / OpenCL | OpenCL activo; 40 fotogramas 640×480 con los parámetros de la aplicación. Solo eco: diferencia máxima ≤ 1. Con boceto: MAE ≤ 0,1 niveles, ≤ 0,1 % de valores con diferencia > 2 y PSNR ≥ 50 dB | RTX 3060 Laptop, OpenCL 3.0 CUDA. Solo eco: máx. 0. Boceto: máx. 11, MAE 0,0053, 0,012 % > 2, PSNR 69,5 dB. Máx. por etapa (gris / CLAHE / mediana / bilateral / DoG / trazo / boceto / salida): 0 / 1 / 1 / 2 / 0,288 / 13 / 13 / 5 | **PASA** |
| T27 | Distintos tamaños | 320×240, 641×479 (impar, no múltiplo de las teselas 8×8 de CLAHE), 1280×720 y 1920×1080, 15 fotogramas cada uno: salida del tamaño de la entrada, MAE ≤ 0,1 y ≤ 0,1 % > 2 | MAE 0,0094 / 0,0033 / 0,0048 / 0,0025; máx. 14 / 5 / 11 / 8; % > 2: 0,047 / 0,004 / 0,018 / 0,004 | **PASA** |
| T28 | Cambios de parámetros en marcha | 80 fotogramas con 9 cambios (kernel 3..31, bilateral 0..25, mediana 1..15 con su caída a CPU, morfología, CLAHE, capas y separación, boceto y efecto): mismo tamaño y mismo búfer en los dos pipelines; diferencia media ≤ 0,5 en cada fotograma | 0 fotogramas con fallos; peor diferencia media 0,0070 | **PASA** |
| T29 | Sin OpenCL | Con `ocl::setUseOpenCL(false)`, la ruta `UMat` da lo mismo que `Mat` (máx. 0). La aplicación con `OPENCV_OPENCL_DEVICE=disabled` y `--opencl` avisa, termina con código 0, procesa 170 fotogramas y su vídeo difiere ≤ 3 del núcleo CPU | Máx. 0; código 0; "OpenCL: no disponible…" y el aviso; 170 fotogramas; diferencia media 1,42 | **PASA** |
| T30 | Memoria e historial estables | 400 fotogramas 640×480 con N = 9 y Δ = 10: búfer = min(t, 81) en CPU y OpenCL; RAM y VRAM del proceso crecen ≤ 16 MB entre los fotogramas 200 y 400 (una fuga de un fotograma por iteración sumaría ≥ 184 MB) | 0 fotogramas con búfer incorrecto; RAM 397,1 → 397,1 MB; VRAM 208 → 208 MB | **PASA** |
| T31 | Aplicación con `--opencl` | Anuncia el dispositivo, procesa 170 fotogramas, imprime tiempos y memoria y exporta lo mismo que el núcleo CPU (diferencia ≤ 3, MJPG) | Dispositivo anunciado; 170 fotogramas; diferencia 1,42; "subida 0,19 + núcleo 1,31 + bajada 0,18 = 1,68 ms"; RAM pico 250,2 MB, VRAM 130 MB | **PASA** |

T01–T25 siguen pasando con las mismas cifras de las secciones E y F. Comparadas línea por línea con el registro de la Etapa 1, solo cambia el tiempo de T11 (3,10 → 3,22 s); el pipeline CPU convertido en plantilla da resultados idénticos. **Resumen: 31 pasan, 0 fallan, 0 omitidas** con OpenCV 4.14, con 5.0 y con ASan + UBSan.

Los umbrales de T26–T28 salen del análisis de error de [FUNDAMENTO_TECNICO.md (A.6)](FUNDAMENTO_TECNICO.md). CLAHE y el bilateral en OpenCL redondean distinto en unos pocos píxeles; el trazo amplifica esa diferencia (|ΔD| ≤ G·|ΔE| + 1); el eco la reparte entre las capas. El resultado esperable es un MAE de centésimas con máximos aislados de unas decenas de niveles, no una diferencia nula.

### D.4 Verificaciones adicionales

| Verificación | Resultado |
|---|---|
| OpenCV 5.0 (compatibilidad) | 0 avisos; 31/31; OpenCL encuentra la misma GPU (T26: MAE 0,0054, PSNR 69,4 dB) |
| ASan + UBSan (OpenCV 4.14) | 31/31 sin ningún informe. La única supresión es la de 4 reservas (183 bytes) que el driver hace al iniciarse en `libnvidia-opencl.so`. Sin `protect_shadow_gap=0`, el driver no puede crear el contexto bajo ASan y T26 queda omitida |
| Interfaz con ventanas (Qt offscreen, OpenCV 5.0), modo CPU y `--opencl`, los 795 fotogramas de `vtest.avi` | Código 0 en los dos modos: barritas, métricas en pantalla, consulta a `nvidia-smi` en segundo plano y lienzo de depuración con `UMat` |
| Benchmark completo (23 configuraciones × 3 pipelines), dos corridas | Resultados y análisis en [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md); diferencia entre corridas ≤ 4,7 % en OpenCL y ≤ 3,6 % en la CPU sin IPP |
| Aplicación sin ventanas en cada modo (memoria y tiempos) | CPU 104 MB de RAM y 0 de VRAM; OpenCL 272 MB de RAM y 146 MB de VRAM (sección 4.8 del informe) |
| Compilación JIT | Primer fotograma: 874–924 ms con las cachés de OpenCV y del driver vacías; 6,9 ms con las dos llenas (sección 4.5) |

### D.5 Hallazgos durante la etapa

Descritos en la sección 6 de [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md):

1. El bilateral de IPP (CPU por defecto) usa un solo hilo hasta 1280×720, y por eso la CPU se mide con y sin IPP.
2. La GPU baja su estado de energía cuando la carga llega a ráfagas.
3. La compilación JIT quedaba fuera del cronómetro en la primera versión del barrido.
4. Había un CSV mal formado.
5. OpenCL necesita `protect_shadow_gap=0` bajo ASan.

### D.6 Pendiente de validar

- La webcam: no estaba conectada.
- Las ventanas con OpenCV 4.14 (GTK3) en la sesión Wayland: la interfaz solo se ejecutó con Qt offscreen y OpenCV 5.0.
- La tecla `b` y las barritas `OpenCL` e `IPP` movidas con el ratón, y la demostración en vivo con `nvidia-smi` al lado.

## E. Etapa 1 del integrador: modo eco con boceto (21 de noviembre de 2026)

Rama `feat/integrador-etapa1-eco-boceto`. Compilación desde cero con OpenCV 4.14 (versión principal) y comprobación aparte con OpenCV 5.0.

### E.1 Entorno

| Componente | Versión / estado |
|---|---|
| Sistema | CachyOS, kernel 7.3.3-1-cachyos |
| Compilador y construcción | GCC 16.2.1, CMake 4.4.5 |
| OpenCV principal | 4.14.0, compilado el 14 de octubre según el tutorial del docente en `~/vision-computador/librerias/opencv-4.14.0-cuda`; interfaz GTK3 |
| OpenCV de compatibilidad | 5.0.0 del sistema (pacman); interfaz Qt6 |
| Webcam | No conectada durante esta etapa |

### E.2 Comandos ejecutados

```bash
rm -rf build && cmake -S . -B build      # OpenCV 4.14.0 (resultados/compilacion.txt)
cmake --build build -j8                  # 0 avisos del proyecto con -Wall -Wextra
cd build && ctest -j4                    # 25/25 (resultados/ctest.txt)
./pruebas.bin ./vision.bin               # tabla completa (resultados/salida_pruebas.txt y reporte_pruebas.md)
# Compatibilidad, en una carpeta temporal fuera del proyecto:
cmake -S . -B <tmp>/build-cv5 -DOpenCV_DIR=/usr/lib/cmake/opencv5 && cmake --build <tmp>/build-cv5 && ctest   # 25/25
```

La configuración con 4.14 muestra un aviso de CMake (`CMP0146`, el módulo FindCUDA) que sale del `OpenCVConfig.cmake` de ese build con CUDA, no del proyecto. Forzar la política solo lo cambiaba por otro aviso, así que se dejó.

### E.3 Resultados de las pruebas del modo eco (T17–T25)

Fotogramas sintéticos generados en las propias pruebas: niveles uniformes (T18), el rectángulo de T01–T16 sin ruido (T20), la pared con textura de la demostración con un sujeto que la cruza (T19), patrones para cada filtro (T22) y la persona esquemática que esquiva proyectiles (T23, T25). Cada prueba compara con la definición matemática calculada aparte, no con la propia clase.

| ID | Caso | Esperado | Observado | Resultado |
|---|---|---|---|---|
| T17 | Pesos y preset | 9 casos de pesos conocidos con error < 1e-12; suma = 1 para N = 1..9, α = 0..100 % y 1..N capas disponibles; preset N = 5, Δ = 2, α = 20 %, sin boceto | Error 1,1e-16; \|suma − 1\| máx. 6,7e-16; preset correcto | **PASA** |
| T18 | Capas t − kΔ y búfer | 7 configuraciones × 100 fotogramas: salida = Σ w_k·v(t − kΔ) con error ≤ 0,5; búfer = min(t + 1, (N − 1)Δ + 1) | Error máx. 0,500 niveles; 0 instantes con búfer incorrecto; búfer máx. 81 (N = 9, Δ = 10) | **PASA** |
| T19 | Fondo estático | Sin ruido: diferencia 0 en color y en boceto; con ruido σ = 4: error del fondo ≤ 0,55 del de la entrada (teoría 0,45) y parpadeo del boceto ≤ 0,7 del de una capa | Diferencia 0 y 0; error 3,18 → 1,41 (razón 0,44); parpadeo 0,09 → 0,04 (razón 0,45) | **PASA** |
| T20 | Composición | Diferencia ≤ 1 con O = B + (suma de los w_k que cubren cada píxel), con copias solapadas y separadas; opacidad = w_k ± 0,02 | Diferencia 0; opacidades 0,600 / 0,100 / 0,100 / 0,100 / 0,100 con α = 60 % | **PASA** |
| T21 | Kernel DoG | k = 3..31: centro > 0, esquina < 0, \|suma\| < 1e-6, simétrico, ≈ 0 en zona plana; borde: E < 0 oscuro, E > 0 claro, antisimétrico y lineal; trazo solo en el lado oscuro | \|suma\| 1,7e-8; asimetría 0; zona plana 6,3e-6; borde k = 11: −8,61 / +8,61, con la mitad de contraste −4,30; trazo: 256 px oscuro, 0 claro | **PASA** |
| T22 | 4 filtros | Apagados copian su entrada; CLAHE: trazo en penumbra ≥ 1,3× y cociente oscura/clara +0,15; mediana quita ≥ 90 % del trazo de impulsos; bilateral quita ≥ 70 % del de la textura y conserva ≥ 70 % del borde; la dilatación aumenta el área | Identidades correctas; CLAHE 33,8 → 52,5 y 0,49 → 0,69; mediana 3113 → 0 px; bilateral 3360 → 0 px en la textura, borde 122,2 → 127,4; áreas 293 / 493 / 705 / 917 px | **PASA** |
| T23 | Orden e interruptores | Salida = Σ w_k·Boceto(I(t − kΔ)) (≤ 1); trazo en la zona de los ecos ≥ 1,3× el del orden contrario; al apagar el boceto el búfer se reinicia; efecto apagado = entrada | Diferencia 0 (boceto) y 0 (color); 30,6 frente a 12,1; búfer 1 tras el cambio; efecto apagado: diferencia 0 y búfer vacío | **PASA** |
| T24 | Extremos | 8 combinaciones × 12 fotogramas y 7 entradas raras con la carga máxima de filtros, sin fallos | 0 comprobaciones fallidas; 7/7 entradas raras | **PASA** |
| T25 | Aplicación en modo eco | Sin `--modo` usa el eco; 170 fotogramas 640×360; diferencia con EcoBoceto en memoria ≤ 3 (MJPG) | Modo eco anunciado; 170 fotogramas (+0); 640×360; diferencia media 1,42 | **PASA** |

T01–T16 (modo siluetas) siguen pasando con las mismas cifras de la sección F. Solo cambian T11 (ahora usa el modo eco por defecto: 170 fotogramas en 3,10 s) y los tamaños de archivo de T13. T12 pide `--modo siluetas` porque compara con `GeneradorEstelas`. **Resumen: 25 pasan, 0 fallan, 0 omitidas** con OpenCV 4.14 y también con 5.0.

### E.4 Verificaciones adicionales

| Verificación | Resultado |
|---|---|
| ASan + UBSan (compilación aparte con `-fsanitize=address,undefined`, OpenCV 4.14) | 25/25 sin ningún informe |
| OpenCV 5.0 (compatibilidad) | 0 avisos; 25/25 |
| Ventanas y barritas con Qt offscreen (OpenCV 5.0), modos eco y siluetas | Código 0; 170 fotogramas; el vídeo exportado es idéntico (diferencia 0) al de `--sin-ventanas` |
| Errores de línea de comandos (`--modo nada`, `--modo` sin valor) | Código 1 con mensaje |
| Tiempo orientativo en la aplicación (T11, CPU, OpenCV 4.14) | 170 fotogramas de 640×360 con eco y boceto en 3,10 s (unos 18 ms por fotograma, incluida la lectura del vídeo). No es un benchmark: la medición CPU frente a OpenCL es la Etapa 2 |
| Boceto en imágenes reales del repositorio (San Basilio y un gato del dataset de clase), valores por defecto | `resultados/etapa1_boceto_imagenes_reales.png` |

### E.5 Hallazgos durante la etapa

1. **CLAHE y los histogramas de dos niveles.** La primera versión de T22 esperaba que CLAHE duplicara el trazo de un cuadrado de 40 sobre 52, y solo subió 1,46 veces. Con límite de recorte 2,0, CLAHE recorta los dos picos del histograma y casi no estira esa diferencia: actúa donde el histograma es continuo y estrecho, como en una zona en penumbra. El caso se cambió por una escena con iluminación desigual (I = L · R). Fue un error en el diseño de la prueba, no del código.
2. **Memoria compartida entre etapas (corregido antes de compilar).** Si un filtro apagado se asignaba con `=`, dos etapas compartían la misma imagen y, al reactivar el bilateral, su entrada y su salida serían la misma, algo que OpenCV no admite. Se usa `copyTo`. T24 lo ejercita con parámetros extremos y cambios de tamaño.
3. **Valores por defecto del boceto.** Con ganancia 25 y k = 9, los contornos de imágenes poco nítidas casi no aparecían. Se probaron 25, 50 y 80 con k = 9, 11 y 13 en imágenes reales del repositorio, y se fijaron ganancia 50, k = 11 y τ = 1.

### E.6 Pendiente de validar

- El modo eco con la webcam: no estaba conectada.
- Las ventanas con OpenCV 4.14 (GTK3) en la sesión Wayland: solo se probó la interfaz con Qt offscreen (OpenCV 5.0), porque no hay Xvfb.
- La tecla `r` y las barritas movidas con el ratón.
- El rendimiento con 1280×720 y con kernels grandes: medido en la Etapa 2 (sección D y [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md)).

## F. Interciclo: modo siluetas (5 de noviembre de 2026)

### F.1 Entorno

| Componente | Versión / estado |
|---|---|
| Sistema | CachyOS (Arch Linux), kernel 7.2.9-2-cachyos, x86_64; KDE Plasma sobre Wayland, pantalla 1920×1080 |
| Compilador | GCC 16.2.1 (`g++`), C++17 |
| Construcción | CMake 4.4.4, GNU Make 4.4.1 |
| OpenCV | 5.0.0 (paquete `opencv` de pacman), encontrado por CMake en `/usr/lib/cmake/opencv5`; GUI Qt6 6.12, vídeo FFMPEG + GStreamer + V4L2, paralelismo TBB |
| Webcam | Cámara integrada del portátil (`Integrated Camera`, `/dev/video0`), conectada a mitad del trabajo. Las pruebas automáticas no la usan |
| Herramienta opcional | `ffmpeg`, solo para unir los vídeos de la demostración lado a lado |

### F.2 Comandos ejecutados

```bash
rm -rf build
cmake -S . -B build              # OpenCV 5.0.0 encontrado sin rutas fijas
cmake --build build -j8          # 0 advertencias con -Wall -Wextra (resultados/compilacion.txt)
cd build
ctest -j4                        # 16/16 (resultados/ctest.txt)
./pruebas.bin ./vision.bin       # tabla completa (resultados/salida_pruebas.txt y reporte_pruebas.md)
```

La ejecución final se hizo en una carpeta de compilación nueva fuera del proyecto (equivalente a borrar `build`), para no interrumpir el programa que estaba abierto con la webcam.

### F.3 Resultados de las pruebas automáticas

Las pruebas generan sus propios fotogramas con `cv::Mat`: un fondo uniforme con ruido gaussiano (σ = 4) y un rectángulo de 40×80 que avanza 8 px por fotograma; y, para la demostración, un fondo con textura y una persona esquemática que esquiva proyectiles (ruido σ = 2). Las semillas son fijas: los números se repiten en cada ejecución, salvo los tiempos.

| ID | Caso | Esperado | Observado | Resultado |
|---|---|---|---|---|
| T01 | Procesa una imagen válida sin excepciones | Sin excepciones; salida 320×240 `CV_8UC3` | Sin excepciones; salida 320×240 `CV_8UC3` | **PASA** |
| T02 | La segmentación identifica una región conocida | IoU mínimo ≥ 0,90 (rectángulo, 30 fotogramas) y ≥ 0,85 (persona, 120 fotogramas) | IoU mínimo rectángulo = 0,958; persona = 0,923 (media 0,944) | **PASA** |
| T03 | No detecta movimiento si la escena no cambia | 0 píxeles de sujeto y 0 estelas en 30 fotogramas | 0 píxeles de sujeto; 0 estelas; 0 píxeles de cambio; error del fondo calibrado = 0,02 niveles | **PASA** |
| T04 | El historial nunca supera el máximo | Máximo 5; al final 5; distancia entre estelas = separación | Separación 1: máx. 5, final 5, distancias [1,1,1,1]; separación 3: máx. 5, final 5, distancias [3,3,3,3] | **PASA** |
| T05 | La transparencia baja con la antigüedad | α decreciente en (0; 0,80]; α medido en la imagen = teórico ± 0,05 | Edad 0: 0,80; edad 6: 0,60 (medido 0,60); edad 12: 0,40 (medido 0,40); edad 18: 0,20 (medido 0,20) | **PASA** |
| T06 | El fondo conserva sus píxeles | Diferencia máxima 0 fuera de las siluetas y de su contorno difuminado | 0 niveles en 55 829 píxeles de fondo. Contraejemplo: mezclar fotogramas completos da 0,61 niveles de diferencia media | **PASA** |
| T07 | El sujeto actual queda visible y opaco | Diferencia 0 dentro del sujeto aunque haya estelas debajo | 0 niveles en 2516 píxeles; 5151 píxeles de estelas debajo | **PASA** |
| T08 | Parámetros extremos sin accesos inválidos | 36 combinaciones × 12 fotogramas (Borroso, Difuminado y Canny incluidos, de −999 a 999, y el relleno activado) y 7 entradas raras sin excepciones | 0 comprobaciones fallidas; 7/7 entradas raras correctas (vacía, gris, flotante, 1×1, 2×3, cambios de resolución) | **PASA** |
| T09 | Sin cámara: error controlado | Código 1 y "No se pudo abrir la cámara 99" | Código 1; `ERROR: No se pudo abrir la cámara 99` | **PASA** |
| T10 | Archivo inexistente: error controlado | Código 1 y "el archivo de vídeo no existe" | Código 1; `ERROR: el archivo de vídeo no existe: …/no_existe.mp4` | **PASA** |
| T11 | El final del vídeo termina sin bloquearse | Código 0 y 170 fotogramas antes de 120 s | Código 0; 170 fotogramas; 0,70 s | **PASA** |
| T12 | Vídeo exportado correcto | 170 fotogramas de 640×360; diferencia con el procesamiento en memoria ≤ 3; fondo lejano ≤ 3; ≥ 3 estelas visibles en t = 100 | 170 fotogramas (+0 sobrantes); 640×360; diferencia media 1,20; fondo lejano máx. 1,05; 5 estelas visibles | **PASA** |
| T13 | Sin recursos externos ocultos | Carpeta vacía al inicio; al final solo los 2 vídeos generados | Vacía al inicio; código 0; `demo_entrada.avi` (2197 KiB) y `demo_estelas.avi` (2288 KiB), creados durante la prueba | **PASA** |
| T14 | `absdiff` consecutivo no da el cuerpo completo | IoU medio: resta con el fondo ≥ 0,90; `absdiff` consecutivo < 0,50 | 0,964 frente a 0,167 | **PASA** |
| T15 | Borroso y Difuminado | Borde duro ≤ 2 columnas de transición y Difuminado 10 ≥ 6; sin halo oscuro (R ≥ 147); Borroso 8 baja el ruido dentro de la estela a < 80 %; fondo lejano sin cambios | Borde duro 0 columnas y difuminado 7; R mínimo 149,5; ruido 2,81 → 1,84; fondo lejano 0 | **PASA** |
| T16 | Cara del color de la pared | Con cabello: sin ayudas la cara se pierde (< 50 %); con Canny (por defecto) o con relleno se recupera (≥ 95 %). Sin cabello: el relleno solo no basta (< 50 %) y Canny sí (≥ 80 %) | Con cabello: sin ayudas 0 %, Canny 100 % (IoU 0,976), relleno 100 %. Sin cabello: relleno 0 %, Canny 100 % | **PASA** |

**Resumen: 16 pasan, 0 fallan, 0 omitidas.** CTest: `100% tests passed out of 16`.

Notas sobre los criterios:

- **T05** se mide con Borroso y Difuminado en 0: comprueba solo la ley de transparencia.
- **T06** compara cada píxel de fondo de la salida con el de la entrada, fuera de las siluetas y de su contorno suave: cualquier duplicación o difuminado del fondo daría una diferencia mayor que 0. El contraejemplo muestra que la prueba distingue los dos métodos.
- **T09** usa la cámara 99 para no depender de si el equipo tiene webcam. Antes de conectar la webcam, `./vision.bin --sin-ventanas` (cámara 0) respondió `ERROR: No se pudo abrir la cámara 0`, código 1.
- **T12** vuelve a procesar el vídeo de entrada dentro de la prueba y lo compara con lo que exportó la aplicación; la diferencia de 1,20 niveles es la pérdida del códec MJPG.
- **T13** se complementó ejecutando `ctest` sin red (abajo).
- **T02 y T14** dan algo menos que antes de añadir Canny (rectángulo 0,995 → 0,958): Canny suma ~1 px de borde alrededor del sujeto.
- **T16** reproduce la cara del usuario con la webcam: una cara que difiere solo 25 niveles del fondo (umbral 35), con ojos y boca oscuros, sobre un suéter oscuro, con y sin cabello encima.
- **T15** usa estelas separadas 80 px y mide el perfil del canal R a través del contorno, promediando 40 filas para quitar el ruido. El sujeto es más rojo que el fondo: si el negro de fuera de la silueta se mezclara, el contorno bajaría del valor del fondo.

### F.4 Verificaciones adicionales

| Verificación | Comando | Resultado |
|---|---|---|
| Accesos inválidos a memoria y comportamiento indefinido | Compilación aparte con `-fsanitize=address,undefined` y `ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./pruebas.bin ./vision.bin` | 16/16 sin ningún informe de los sanitizadores (la `vision.bin` de T09–T13 también estaba instrumentada) |
| Sin red | `unshare -rn ctest -j4` | 16/16 |
| Ventanas y trackbars (`namedWindow`, `createTrackbar`, `getTrackbarPos`, `imshow`, `waitKey`) | `QT_QPA_PLATFORM=offscreen ./vision.bin demo_entrada.avi --salida gui_salida.avi` | Código 0; 170 fotogramas; el vídeo es idéntico (diferencia máxima 0) al de `--sin-ventanas` |
| Ventanas y trackbars bajo los sanitizadores | La misma orden con la `vision.bin` compilada con `-fsanitize=address,undefined` | Código 0; 170 fotogramas; ningún informe |
| Exportación `.mp4` | `./vision.bin demo_entrada.avi --sin-ventanas --salida salida.mp4` + `ffprobe` | mpeg4, 640×360, 170 fotogramas |
| Errores de línea de comandos | `--inventada`, `--salida` sin nombre, `--salida /directorio/inexistente/x.avi` | Código 1 con mensaje en los tres casos |
| Fragilidad del Ejemplo 7 | `getStructuringElement(MORPH_CROSS, Size(0,0))` en un programa aparte | `cv::Exception`: `anchor.inside(Rect(0, 0, ksize.width, ksize.height))`. Este proyecto limita el kernel a impar ≥ 1 |

### F.5 Webcam real

Durante estas pruebas no se miró ni se conservó ninguna imagen de la cámara; solo se midieron números. El efecto con una persona real lo vio el usuario en su pantalla.

| Verificación | Comando | Resultado |
|---|---|---|
| Detección | `v4l2-ctl --list-devices` y `--list-formats-ext` | `Integrated Camera` en `/dev/video0` (`/dev/video1` es de metadatos); MJPG 1280×720 y 640×480 a 30 fps; YUYV 640×480 a 30 fps |
| Apertura con OpenCV | Programa de diagnóstico que lee 90 fotogramas | Backend GStreamer; 640×480; 30,2 fps medidos; brillo medio 57,8 en los 10 primeros fotogramas y 112,5 en los 10 últimos (la exposición automática tarda unos 3 s en ajustarse); contraste 70,2 (imagen real, sin tapa de privacidad) |
| Programa sin ventanas, cortado con Ctrl+C | `timeout --preserve-status -s INT 8 ./vision.bin 0 --sin-ventanas --salida prueba.avi` | Código 0; fondo calibrado en el fotograma 120 (3 s de espera + 30 de promedio); 230 fotogramas en 8 s; el AVI exportado se abre (640×480, 230 fotogramas). Se borró sin abrirlo |
| Programa con ventanas | `./vision.bin 0` en el escritorio | Primera versión: la imagen no se veía (defecto 3). Con el arreglo: una sesión de 17 796 fotogramas (unos 10 minutos a 30 fps) terminó normalmente (código 0). La versión con Borroso y Difuminado: sesión de 17 040 fotogramas (unos 9,5 minutos); la tecla `f` recapturó el fondo, que quedó listo 120 fotogramas después (3 s de espera + 30 de promedio), y terminó normalmente (código 0) |
| Cara del usuario | Capturas de pantalla del usuario (Umbral 56 y 91) | La máscara tenía un hueco donde estaba la cara (piel parecida a la pared crema) y las estelas se pintaban sobre ella. Se reprodujo en T16 y se añadieron los bordes de Canny (activados por defecto) y el relleno vertical (opcional) |

### F.6 Defectos encontrados durante el desarrollo

1. **Compilación: `contourArea` no declarada.** En OpenCV 5 esa función pasó del módulo `imgproc` al nuevo módulo `geometry`, que OpenCV 4 no tiene (lo mismo ocurre con `boundingRect`). Se usa `connectedComponentsWithStats`, que está en `imgproc` en ambas versiones, para el área y el recuadro de cada región.
2. **Primera ejecución de CTest: T02 falló** (IoU mínimo 0,042 = 3200 / 76 800: en algún fotograma la máscara cubría toda la imagen). Diagnóstico: el **fotograma sintético de entrada** llegaba con el canal R entero en 0 o en 255. La causa estaba en el generador de ruido de las pruebas, que llamaba `rng.fill(ruido, RNG::NORMAL, 0, sigma)` con escalares sueltos: en este OpenCV 5.0.0 eso dejó valores basura en el tercer canal en 31 de 60 fotogramas de un programa de diagnóstico; con `Scalar::all(0), Scalar::all(sigma)` hubo 0 de 60. El fallo dependía del estado de la memoria, por eso cambiaba según los hilos y la optimización, y con AddressSanitizer no aparecía. El código de la aplicación no tenía el defecto (no pasa escalares sueltos a parámetros `InputArray`). Corrección: `Scalar::all(...)` más una verificación con `meanStdDev` que detiene la prueba si el ruido generado no tiene media ≈ 0 y desviación ≈ σ.
3. **Ventanas en Wayland: la imagen no se veía.** En la captura del usuario, `Composicion` mostraba solo los trackbars y `Depuracion` un lienzo diminuto. Medido con `getWindowImageRect` en un programa de prueba (imagen de 640×480 y 6 trackbars):

   | Plataforma de Qt | Modo de ventana | Imagen mostrada |
   |---|---|---|
   | Wayland | `WINDOW_AUTOSIZE` | 1×1 |
   | Wayland | `WINDOW_NORMAL` + `resizeWindow` | 36×27 |
   | XWayland (xcb) | `WINDOW_AUTOSIZE` | 640×480 |
   | XWayland (xcb) | `WINDOW_NORMAL` + `resizeWindow` | 276×207 |

   Corrección: `setenv("QT_QPA_PLATFORM", "xcb;wayland", 0)` antes de crear las ventanas (con la lista, Qt eligió xcb: 640×480; si no hubiera XWayland, usaría Wayland), y la composición se muestra a 960 px de ancho porque el usuario la pidió más grande.
4. **Compilación: `DIST_L2` no declarada.** En OpenCV 5 la constante pasó al módulo `geometry` aunque `distanceTransform` sigue en `imgproc`. Se usa su valor (2) con un nombre propio, `DISTANCIA_EUCLIDEA`, para no depender de un módulo que OpenCV 4 no tiene.
5. **El relleno vertical activado por defecto hizo fallar T02** (IoU de la persona 0,588): en la demostración, un proyectil pegado al torso se unió con los pies y el relleno llenó todo lo que había entre ambos. Como Canny solo ya recupera la cara en T16, el relleno quedó apagado por defecto y T02 volvió a 0,923.

### F.7 Evidencias

| Archivo en `resultados/` | Contenido |
|---|---|
| `comparacion_esquiva_t100.png` | Original y composición en plena esquiva: estelas borrosas y difuminadas que se desvanecen, sujeto actual nítido, fondo intacto, proyectiles sin estela |
| `comparacion_desvanecimiento_t140.png` | La persona ya se detuvo: las estelas se apagan |
| `demo_comparacion.mp4` | Vídeo de la demostración lado a lado (H.264, 1280×360, 170 fotogramas) |
| `borde_duro_difuminado_borroso.png` | Prueba T15 ampliada: borde duro, Difuminado 10 y Borroso 8 |
| `cara_camuflada.png` | Prueba T16: con cabello, sin ayudas y con Canny; sin cabello, solo relleno y con Canny |
| `segmentacion_vs_absdiff_t15.png` | Verdad, resta con el fondo y `absdiff` consecutivo |
| `mascara_persona_t100.png` | Máscara de la persona: verde acierto, rojo falta, azul sobra (un proyectil sobre el cuerpo) |
| `alfa_por_edad.png` | Composición de T05 (α = 0,6 / 0,4 / 0,2) |
| `reporte_pruebas.md`, `salida_pruebas.txt`, `ctest.txt`, `compilacion.txt` | Salidas completas de la ejecución final |

El vídeo lado a lado se armó con `ffmpeg` a partir de los vídeos que genera T12:

```bash
ffmpeg -i build/pruebas_salida/T12/demo_entrada.avi -i build/pruebas_salida/T12/demo_estelas.avi \
       -filter_complex hstack -c:v libx264 -pix_fmt yuv420p -crf 23 resultados/demo_comparacion.mp4
```

### F.8 Verificaciones que no se pudieron realizar

- **Calidad del efecto con una persona real.** No se miraron imágenes de la cámara; solo el usuario vio el resultado. Sombras, desenfoque de movimiento y cambios de luz con la webcam no se midieron con números.
- **Canny y relleno con la cara real.** Se midieron con la escena sintética de T16; falta que el usuario confirme con su cámara que la cara ya no queda como un hueco.
- **Teclas** `p` y `g`: no se comprobaron. La tecla `f` sí funcionó con la webcam (sección 5).
- **OpenCV 4.** No está instalado; el proyecto solo se compiló con OpenCV 5.0.0.
- **Resoluciones altas.** La webcam admite 1280×720, pero OpenCV la abrió a 640×480; no se probó el programa a 1280×720 o más.
