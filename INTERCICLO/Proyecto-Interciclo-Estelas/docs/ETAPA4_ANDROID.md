# Etapa 4: aplicación Android nativa (C++ con OpenCV, JNI y OpenCL)

> Volver al [README](../README.md) · Etapa 3: [ETAPA3_VTK.md](ETAPA3_VTK.md) · Etapa 2: [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md) · Pruebas: [PRUEBAS.md](PRUEBAS.md)

Proyecto integrador, Parte I · Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev. Rama `feat/integrador-etapa4-android`, 21 de noviembre de 2026.

> **Actualización de la Etapa 5:** se agregaron el peso del kernel DoG (parámetro 17), el % de CPU del proceso en las métricas y el registro, y un APK por ABI. Pruebas: 45 de escritorio y 11 instrumentadas. Detalle en la sección A de [PRUEBAS.md](PRUEBAS.md) y en [`docs/entrega/`](entrega/).

> **Nota del 24 de noviembre de 2026:** la app, ya como Eco Boceto 1.2 y 1.3, se probó en un teléfono físico, un Samsung Galaxy A56 (Android 17), solo en la CPU: OpenCV no encontró allí un runtime OpenCL utilizable. Resultados en [APP_ECO_BOCETO.md](APP_ECO_BOCETO.md), sección 14, y en la sección B.6 de [PRUEBAS.md](PRUEBAS.md). El resto de este documento conserva el estado del 21 de noviembre.

**Estado:** la app compila (APK de depuración), se instala y funciona en un **emulador** de Android 16 (x86_64, sin OpenCL). **Todavía no se probó en un teléfono físico**: durante esta etapa no hubo ninguno conectado (`adb devices` vacío y `lsusb` sin dispositivo Android). Por eso este documento no trae mediciones de teléfono, y cada cifra dice si es del emulador o del escritorio. La sección 10.5 describe la validación pendiente con el teléfono.

## 1. Resumen

- **Una app Android que usa el mismo núcleo C++ del escritorio.** La interfaz está en Java. Cada fotograma va por JNI a C++, donde `ProcesadorAndroid` lo adapta (RGBA de la cámara a BGR) y lo procesa con `EcoBocetoT<Mat>` (CPU) o `EcoBocetoT<UMat>` (OpenCL). `EcoBoceto.cpp`, `Rendimiento.cpp` y `Utilidades.cpp` se compilan **desde la carpeta del proyecto, sin copias**: el algoritmo no está repetido en Java.
- **La app tiene:**
  - cámara en tiempo real con Camera2;
  - cuatro vistas: estelas, original, original | estelas y etapas del boceto;
  - modo eco con boceto o modo siluetas del interciclo;
  - controles de N, Δ, peso actual, kernel DoG, los cuatro filtros, umbral del trazo y color;
  - un interruptor OpenCL que solo se habilita si hay un dispositivo;
  - métricas por segundo (ms por parte, JNI, extremo a extremo, FPS en pantalla, RAM y estado térmico), guardadas en un CSV;
  - un botón de benchmark que usa las mismas funciones del escritorio.
- **Ciclo de vida:**
  - el procesamiento ocurre en el hilo de la cámara, nunca en el principal;
  - pausar detiene la cámara y reanudar la vuelve a abrir;
  - al girar, la actividad no se recrea y el eco empieza de nuevo, porque cambia el tamaño del fotograma;
  - si Android recrea la actividad, los parámetros se conservan;
  - al cerrar se libera la memoria nativa.
- **OpenCL:** se consultan `cv::ocl::haveOpenCL()`, `cv::ocl::useOpenCL()` y el dispositivo real; sin dispositivo, la app usa la CPU y lo dice. El emulador no tiene runtime OpenCL. Allí la ruta `UMat` da **exactamente** la misma salida que la CPU, y la app la rotula «UMat sin OpenCL (CPU)», nunca GPU.
- **Pruebas:**
  - **escritorio:** 44 de 44 con OpenCV 4.14 y con 5.0, es decir, las 39 anteriores más T40–T44 de la capa nativa;
  - **Android:** 9 de 9 pruebas instrumentadas (JNI y ciclo de vida) en el emulador.

| Dónde | Qué se validó | Estado |
|---|---|---|
| Escritorio (CachyOS, RTX 3060) | Capa nativa: equivalencia con el núcleo, parámetros, historial, OpenCL con y sin dispositivo, errores, giro, fugas y benchmark (T40–T44) | **Validado**: 44/44 con 4.14 y con 5.0 |
| Emulador, Android 16 x86_64 | Puente JNI, ciclo de vida con la cámara virtual, ausencia de OpenCL, interfaz, benchmark y registro | **Validado**: 9/9, capturas y archivos |
| Teléfono físico | Cámara real, OpenCL del fabricante, rendimiento y estrangulamiento térmico | **Pendiente**: no hubo teléfono conectado |

## 2. Versiones instaladas (verificadas en este equipo)

Todo se instaló en la carpeta personal, sin tocar drivers, CUDA, el OpenCV de escritorio ni la configuración del sistema.

| Herramienta | Versión | Dónde |
|---|---|---|
| Android Studio | Rabbit 2, 2026.2.2 Patch 2 (`AI-262.10968.63.2622.16975389`) | `~/aplicaciones/android-studio` (3,6 GB) |
| JDK | OpenJDK 25.0.4 (el JBR de Android Studio) | `~/aplicaciones/android-studio/jbr` |
| Gradle | 9.6.0 (SHA-256 comprobado con el publicado por Gradle) | `~/aplicaciones/gradle-9.6.0` y el wrapper de `android/` |
| Android Gradle Plugin | 9.5.2. Pide Gradle ≥ 9.6.0 y JDK ≥ 17, y admite hasta la API 37 | Google Maven (caché `~/.gradle`, 751 MB) |
| SDK Platform | android-37.0 (Android 17), rev. 2 | `~/Android/Sdk` (7,9 GB con todo lo de abajo) |
| Build-Tools, Platform-Tools, cmdline-tools | 37.0.0, 37.0.3, 23.0 | `~/Android/Sdk` |
| NDK | 30.0.16248370 | `~/Android/Sdk/ndk` |
| CMake del SDK | 3.22.1 (la del tutorial) | `~/Android/Sdk/cmake` |
| Emulador e imagen | 37.3.10; `android-36;google_apis;x86_64` rev. 7 (Android 16) | AVD `estelas_api36` (2 GB) |
| OpenCV Android SDK | 4.14.0: TBB 2022.1; IPP en x86_64; KleidiCV (NEON y SVE2) en arm64 | `~/vision-computador/librerias/OpenCV-android-sdk` (979 MB) |
| OpenCV de escritorio | 4.14 (con OpenCL) y 5.0 del sistema, sin cambios | — |

Diferencias con el tutorial:
- **Android Studio:** el tutorial usa Rabbit 1 y aquí está Rabbit 2, la versión publicada al instalar.
- **JDK:** el tutorial elige un Java 27 del sistema (`/usr/lib/jvm/java-27-openjdk`), que este equipo no tiene. Se usa el JBR que trae Android Studio, así no hace falta instalar nada global.

## 3. Arquitectura

```mermaid
flowchart TB
    subgraph J["Interfaz Android (Java)"]
        MA["MainActivity<br/>CameraActivity + CvCameraViewListener2<br/>controles, métricas, registro CSV, benchmark"]
        VC["VistaCamara<br/>JavaCamera2View (Camera2)<br/>mide el tiempo extremo a extremo"]
        PJ["Procesador<br/>métodos native (synchronized)"]
    end
    subgraph B["Puente JNI (C++)"]
        NL["native-lib.cpp<br/>direcciones de cv::Mat, int[] de parámetros,<br/>excepciones de C++ convertidas en excepciones de Java"]
    end
    subgraph C["Capa nativa (C++17, sin JNI)"]
        PA["ProcesadorAndroid<br/>RGBA a BGR, CPU u OpenCL, vistas, tiempos"]
    end
    subgraph N["Núcleo del escritorio (los mismos archivos)"]
        EB["EcoBoceto.cpp<br/>EcoBocetoT#lt;Mat#gt; y EcoBocetoT#lt;UMat#gt;"]
        UT["Utilidades.cpp<br/>GeneradorEstelas (siluetas)"]
        RE["Rendimiento.cpp<br/>medirPipeline, compararPipelines,<br/>describirOpenCL, memoriaRAMMB"]
    end
    OCV["libopencv_java4.so (OpenCV 4.14)"]
    CL["libOpenCL.so del fabricante, si existe"]
    CPU["CPU: TBB + KleidiCV (arm64) o IPP (x86_64)"]
    VC -- "fotograma, en el hilo de la cámara" --> MA
    MA --> PJ --> NL --> PA
    PA --> EB
    PA --> UT
    PA --> RE
    EB --> OCV
    UT --> OCV
    RE --> OCV
    OCV --> CL
    OCV --> CPU
```

Un fotograma, de la cámara a la pantalla:

```mermaid
sequenceDiagram
    participant Cam as Camera2 (ImageReader)
    participant H as Hilo de la cámara
    participant A as MainActivity.onCameraFrame
    participant J as Procesador (JNI)
    participant P as ProcesadorAndroid (C++)
    participant E as EcoBocetoT#lt;M#gt;
    Cam->>H: imagen YUV_420_888
    H->>A: CvCameraViewFrame, girado según la pantalla
    A->>A: frame.rgba() (YUV a RGBA)
    A->>J: procesar(rgba, salida, int[] parámetros)
    J->>P: fijarParametros y procesar(Mat&, Mat&)
    P->>P: RGBA a BGR; guarda el fotograma para el benchmark
    alt OpenCL
        P->>E: copyTo(UMat), procesar, ocl::finish, copyTo(Mat)
    else CPU
        P->>E: procesar(Mat)
    end
    P->>P: compone la vista pedida; BGR a RGBA
    P-->>J: tiempos en ms y si OpenCL estuvo activo
    J-->>A: double[7]
    A-->>H: Mat de salida
    H->>H: Utils.matToBitmap y dibujo en el SurfaceView
```

Hilos y memoria:
- **Hilo principal:** solo arma la interfaz y cambia parámetros. Cada cambio publica un arreglo nuevo (`volatile int[]`), y el hilo de la cámara lee el último en cada fotograma, sin bloqueos.
- **Hilo de la cámara:** hace todo el procesamiento. La detección de OpenCL y el benchmark corren cada uno en su propio hilo.
- **Liberación segura:** los métodos de `Procesador` son `synchronized`, así que liberar el objeto nativo nunca coincide con un fotograma en curso. Además, `disableView()` espera a que termine el fotograma que se está procesando.
- **Una sola copia de OpenCV:** la librería propia enlaza `libopencv_java4.so`, la misma que carga `OpenCVLoader.initLocal()`. Así hay una sola copia de OpenCV, y de su estado OpenCL, en el proceso.

## 4. Estructura JNI y C++

| Archivo | Contenido |
|---|---|
| `android/app/src/main/cpp/ProcesadorAndroid.hpp/.cpp` | Capa nativa sin JNI: parámetros, conversión RGBA ↔ BGR, CPU u OpenCL, vistas, tiempos y `benchmarkAndroid`. El escritorio la prueba en T40–T44 |
| `android/app/src/main/cpp/native-lib.cpp` | Puente JNI: 9 funciones, validación de la entrada y excepciones hacia Java |
| `android/app/src/main/cpp/CMakeLists.txt` | Estructura del tutorial: `find_package(OpenCV ...)`, `add_library(SHARED ...)`, `target_link_libraries(... android log)`. Compila el núcleo desde la carpeta del proyecto |
| `android/app/src/main/java/ups/giiata/estelas/Procesador.java` | Métodos `native`; carga OpenCV y la librería propia, como el bloque `static` del tutorial |
| `.../MainActivity.java` | Cámara, controles, métricas, registro CSV, benchmark y ciclo de vida |
| `.../VistaCamara.java` | `JavaCamera2View` que mide el tiempo extremo a extremo |
| `android/app/src/main/res/layout/activity_main.xml`, `AndroidManifest.xml` | Interfaz; permiso y características de la cámara; OpenCL opcional (`uses-native-library`); `configChanges` |
| `android/settings.gradle.kts`, `build.gradle.kts`, `app/build.gradle.kts`, `gradle/` | Módulos `:app` y `:opencv`, versiones, NDK, ABIs y wrapper de Gradle 9.6.0 |
| `android/app/src/androidTest/...` | 9 pruebas instrumentadas: `ProcesadorTest` (JNI) y `CicloDeVidaTest` |
| `tests/Pruebas.cpp`, `CMakeLists.txt` | T40–T44, que compilan `ProcesadorAndroid.cpp` en el escritorio |
| `docs/graficas_etapa4.py` | Gráfica de un `registro_*.csv` de la app |

Funciones JNI (`ups.giiata.estelas.Procesador`):

| Java | C++ | Notas |
|---|---|---|
| `long crear()` / `void liberar(long)` | `new` / `delete ProcesadorAndroid` | Liberar dos veces no falla |
| `int[] parametros(long)` | `ProcesadorAndroid::parametros()` | Valores ya normalizados |
| `double[] procesar(long, long rgba, long salida, int[] p)` | `fijarParametros` + `procesar(Mat&, Mat&)` | Devuelve {entrada, subida, núcleo, bajada, vista, total, OpenCL activo} en ms |
| `String describirOpenCL()` | `describirOpenCL()` de `Rendimiento.cpp` | Escribe en logcat `haveOpenCL`, `useOpenCL` y el dispositivo, como el tutorial |
| `boolean openCLDisponible()` | `setUseOpenCL(true)` y `useOpenCL()` | Habilita el interruptor |
| `double memoriaMB(boolean pico)` | `memoriaRAMMB("VmRSS:"` o `"VmHWM:")` | La misma medida del escritorio |
| `long copiarRecientes(long)` + `String benchmark(long, String, int)` | Copia de los 30 últimos fotogramas + `benchmarkAndroid` | Mide sobre la copia, sin bloquear al procesador |

El arreglo de parámetros sigue el orden de `enum Parametro`, con los rangos de los trackbars del escritorio: capas 1–9, separación 1–10, peso 0–100, efecto y boceto 0/1, CLAHE 0–40, mediana 1–15 (impar), bilateral 0–25, dilatación 1–15 (impar), kernel DoG 3–31 (impar), trazo 0–50, color 0–100, OpenCL 0/1, vista 0–3, modo 0/1 y un contador para recapturar el fondo. C++ normaliza todo lo que llega fuera de rango.

**Manejo de errores en la frontera JNI:**

| Situación | Excepción en Java |
|---|---|
| Procesador ya liberado | `IllegalStateException` |
| Dirección de `Mat` nula, o arreglo de parámetros nulo o de otro tamaño | `IllegalArgumentException` |
| Cualquier `cv::Exception`, por ejemplo un fotograma que no es RGBA de 8 bits | `RuntimeException` con el mensaje de OpenCV |

La app atrapa la excepción en `onCameraFrame`, la muestra y deja ver el fotograma original en lugar de cerrarse. Los mensajes usan rutas relativas (`-ffile-prefix-map`), así que el APK no lleva rutas de este equipo.

## 5. OpenCL en Android

### 5.1 Detección: no se supone

- **Al iniciar,** un hilo aparte llama a `describirOpenCL()` (la misma función del escritorio), que consulta:
  - `haveOpenCL()`: si se cargó el runtime;
  - `setUseOpenCL(true)` y luego `useOpenCL()`: si hay un dispositivo usable;
  - `ocl::Device::getDefault()`: nombre, versión, driver, unidades de cómputo y memoria del dispositivo.
- **logcat:** cada consulta deja una línea como en el tutorial:
  ```
  cv::ocl::haveOpenCL()=… cv::ocl::useOpenCL()=… | <dispositivo o motivo>
  ```
- **El interruptor «OpenCL (GPU)»** solo se habilita si `useOpenCL()` es verdadero.
- **En cada fotograma** se llama a `setUseOpenCL(...)` en el hilo de la cámara. En OpenCV el indicador es de cada hilo, y la cámara entrega los fotogramas en su propio hilo. Después de procesar se lee `useOpenCL()`:
  - la etiqueta «OpenCL (UMat)» aparece solo si de verdad estuvo activo;
  - si no, la app muestra «UMat sin OpenCL (CPU)».

  **Usar `cv::UMat` no se presenta como aceleración por GPU.**
- **Manifiesto:** declara `<uses-native-library android:name="libOpenCL.so" android:required="false"/>`, y lo mismo para `libOpenCL-pixel.so`. Desde Android 12, una app solo puede cargar las librerías públicas del fabricante que declara. `required="false"` permite instalarla también en equipos sin OpenCL.

### 5.2 Resultado en el emulador (sin OpenCL)

- **Imagen del emulador:** no trae `/vendor/lib64/libOpenCL*`.
- **logcat** (`resultados/etapa4/emulador/logcat_estelas.txt`):
  ```
  cv::ocl::haveOpenCL()=0 cv::ocl::useOpenCL()=0 | no disponible (OpenCV no encontró el runtime OpenCL)
  ```
- **La app:** deja el interruptor desactivado y explica la limitación (captura 01).
- **Prueba instrumentada:** 12 fotogramas pidiendo OpenCL dan `T_OPENCL = 0` en todos, con una salida idéntica a la de la CPU (diferencia máxima 0,0 y media 0,0).

### 5.3 Operaciones sin versión OpenCL (fallbacks)

Condiciones de la ruta OpenCL, leídas del código fuente de OpenCV 4.14 (`CV_OCL_RUN` de cada función):

| Etapa | Función | Ruta OpenCL en OpenCV 4.14 | Con los parámetros de la app |
|---|---|---|---|
| gris | `cvtColor` | Sí | OpenCL |
| 1 CLAHE | `CLAHE::apply` | Sí, con entrada `CV_8UC1` | OpenCL |
| 2 mediana | `medianBlur` | Solo con ventana 3 o 5 | 5 (por defecto): OpenCL. Con 7 a 15 se ejecuta en la **CPU**, y la app lo avisa como el escritorio |
| 3 bilateral | `bilateralFilter` | 8 bits, hasta 4 canales | OpenCL |
| DoG | `filter2D` (salida `CV_32F`) | Sí, salvo que el grupo de trabajo del dispositivo no cubra el kernel, o que haga falta doble precisión sin soporte | **Depende del dispositivo** (más probable con k grande): hay que mirar el perfil |
| trazo | `convertTo`, `threshold` | Sí | OpenCL |
| dilatación | `morphologyEx(MORPH_DILATE)` | Sí, con borde constante y ancla centrada | OpenCL |
| papel y eco | `cvtColor`, `convertTo`, `multiply`, `addWeighted` | Sí | OpenCL |

OpenCV no informa en tiempo de ejecución qué llamada cayó a la CPU (el aviso existe solo si se compila con `CV_OPENCL_RUN_VERBOSE`). Por eso la app registra los fallbacks de tres maneras:
1. avisa en pantalla la condición conocida (mediana > 5);
2. el benchmark mide el **perfil por etapa** de la CPU y de OpenCL, y una etapa cuyo tiempo en OpenCL no mejora delata un fallback en ese dispositivo;
3. escribe en logcat todo error de la capa nativa.

En el teléfono hay que confirmar esta tabla con el perfil del benchmark.

## 6. Métricas y benchmark

### 6.1 Métricas en vivo

Aparecen en pantalla y se agregan a `registro_<fecha>.csv`, una fila por segundo con las medianas de ese segundo:

| Métrica | Qué mide |
|---|---|
| entrada | RGBA a BGR, en C++ |
| subida, núcleo, bajada | Lo mismo que en la Etapa 2: RAM a memoria del dispositivo; `procesar()` cerrado con `ocl::finish()`; vuelta a la RAM. Con la CPU, subida = bajada = 0 |
| vista | Composición de la vista pedida y BGR a RGBA |
| nativo | Todo lo anterior, medido en C++ |
| JNI | La llamada `procesar` vista desde Java: nativo más el cruce JNI |
| extremo a extremo | Desde que la cámara entrega el fotograma hasta que queda enviado a la pantalla: YUV a RGBA, giro, JNI y C++, copia al `Bitmap` y dibujo. No incluye la exposición del sensor ni la composición final de la pantalla |
| FPS en pantalla | Fotogramas dibujados por segundo: los FPS reales de la cámara dentro de la app |
| RAM y pico | `VmRSS` y `VmHWM` de `/proc/self/status`, como en el escritorio |
| estado térmico y margen | `PowerManager.getCurrentThermalStatus()` (API 29) y `getThermalHeadroom()` (API 30; 1,0 = umbral de estrangulamiento) |
| batería | Temperatura de la batería (`ACTION_BATTERY_CHANGED`) |

### 6.2 Benchmark (botón «Benchmark CPU vs OpenCL»)

1. **Detiene la cámara,** para que la app no compita con la medición, y toma una copia de los 30 últimos fotogramas.
2. **Mide con las mismas funciones del escritorio** (`medirPipeline` y `compararPipelines`) y los parámetros por defecto. Son las filas «defecto» del benchmark de la Etapa 2:
   - 640×480;
   - 1280×720;
   - 640×480 a ritmo de cámara (30 FPS).
3. **Por pipeline:**
   - hace un calentamiento de max(30 fotogramas, búfer, 1 s) que queda fuera de la medición;
   - mide 100 fotogramas;
   - a 640×480, mide además el perfil por etapa.
4. **Con OpenCL,** también calcula la equivalencia sobre 30 fotogramas y guarda las salidas de la CPU y de OpenCL más su diferencia ×50.
5. **Registra el estado térmico** al empezar y al terminar.

Los archivos quedan en `/sdcard/Android/data/ups.giiata.estelas/files/benchmark_<fecha>/`:
- `benchmark_android.md` y `benchmark_android.csv`, con las mismas columnas que el escritorio;
- con OpenCL, además, las imágenes.

### 6.3 Carga prolongada

El registro por segundo sigue mientras la app está abierta. Para ver su evolución:

```bash
python3 docs/graficas_etapa4.py registro.csv grafica.png "título"
```

El script dibuja tres paneles sobre el mismo eje de tiempo: FPS; ms nativo y extremo a extremo; y estado térmico.

### 6.4 Resultados disponibles (sin teléfono)

**Benchmark en el emulador.** Botón de la app, 100 fotogramas medidos. Archivo `resultados/etapa4/emulador/benchmark_20261121_151739/`.

La columna de escritorio es la Etapa 2, primera corrida, en [`resultados/etapa2/benchmark/benchmark.md`](../resultados/etapa2/benchmark/benchmark.md). Medianas en ms por fotograma:

| Configuración | Escritorio CPU (IPP / sin IPP) | Escritorio OpenCL (RTX 3060) | **Emulador CPU** (p95) | Teléfono CPU | Teléfono OpenCL |
|---|---|---|---|---|---|
| 640×480, defecto | 22,17 / 9,56 | 1,43 | **18,28** (35,33) | pendiente | pendiente |
| 1280×720, defecto | 64,21 / 25,73 | 2,99 | **58,87** (71,13) | pendiente | pendiente |
| 640×480, a 30 FPS | 21,36 / 8,98 | 8,83 | **17,86** (21,09) | pendiente | pendiente |

El emulador corre sobre la CPU del portátil (i7-11370H por KVM, 4 vCPU, con TBB e IPP) y **no representa a un teléfono**. Se incluye solo para mostrar que el benchmark funciona de punta a punta con la misma metodología.

**App en vivo en el emulador.** Cámara virtual a 640×480 y CPU. Son medianas de las filas por segundo de `registro_20261121_151525.csv`, sin los 3 primeros segundos; la gráfica es `grafica_registro_emulador.png`.

| Modo y vista | Segundos | FPS en pantalla | Nativo (ms) | JNI (ms) | Extremo a extremo (ms) | RAM (MB) |
|---|---|---|---|---|---|---|
| Eco, Estelas | 378 | 23,6 | 26,4 | 26,5 | 41,5 | 266 |
| Eco, Original \| Estelas | 10 | 20,0 | 32,6 | 32,7 | 49,8 | 244 |
| Eco, Etapas del boceto | 7 | 18,8 | 35,5 | 35,6 | 50,3 | 244 |
| Siluetas, Estelas | 11 | 23,3 | 21,2 | 21,2 | 41,5 | 261 |
| Eco, Estelas, vertical (480×640) | 5 | 16,8 | 33,2 | 33,3 | 58,4 | 264 |

Lo que se lee en esta tabla:
- **El cruce JNI cuesta ~0,1 ms** (JNI − nativo).
- **El resto del camino extremo a extremo** (~15 ms) está fuera de C++: la conversión YUV a RGBA, el giro, la copia al `Bitmap` y el dibujo que hace la vista de cámara de OpenCV en Java.
- **El núcleo en vivo (~26 ms) tarda más que en el benchmark (18 ms),** porque la cámara, la conversión y el dibujo compiten por las mismas 4 vCPU.
- **El emulador no simula calor:** el estado térmico se queda en «ninguno» y la batería en 25,0 °C.

## 7. Escritorio con NVIDIA frente a Android

| Aspecto | Escritorio (Etapas 2 y 3) | Android |
|---|---|---|
| GPU y memoria | RTX 3060 Laptop discreta, con 6 GB de VRAM propia | GPU integrada en el SoC (Adreno, Mali, PowerVR…) que comparte la RAM con la CPU |
| Subida y bajada | Por PCIe 4.0 x4: 0,23 + 0,21 ms a 640×480 | Sin bus externo, aunque la T-API igual copia entre buffers; hay que medirlo en el teléfono |
| Runtime OpenCL | Driver NVIDIA (OpenCL 3.0 CUDA), siempre presente | `libOpenCL.so` del fabricante en `/vendor`, **opcional**. No forma parte de la NDK: muchos equipos no lo traen o no lo exponen a las apps, y el emulador no lo tiene |
| Carga desde la app | Libre | Desde Android 12, solo si la app lo declara (`uses-native-library`) y el fabricante lo lista en `/vendor/etc/public.libraries.txt` |
| CPU | i7-11370H (4 núcleos, 8 hilos) con IPP de Intel; el bilateral de IPP usa un solo hilo | ARM big.LITTLE. OpenCV 4.14 para arm64 trae KleidiCV (NEON y SVE2) y TBB |
| Frecuencias y calor | Estados de energía de NVIDIA (P0 a P8) y ventiladores | DVFS y estrangulamiento térmico sin ventilador: el rendimiento puede caer en minutos. Por eso hay registro por segundo y estado térmico |
| Visualización | HighGUI o VTK (OpenGL) | `SurfaceView` y `Bitmap`: una copia RGBA por fotograma en la CPU |
| Memoria de la GPU | `nvidia-smi pmon` da la VRAM del proceso | Sin root no hay medida por proceso. Con memoria unificada, parte de los buffers OpenCL cuenta en la RAM del proceso; `adb shell dumpsys meminfo` separa «Graphics» y «GL mtrack» |
| Compilación de kernels | JIT de NVIDIA con caché en disco (874–924 ms en frío) | JIT del fabricante; el primer fotograma OpenCL del benchmark lo mide |

## 8. Pruebas

### 8.1 Escritorio: capa nativa (T40–T44)

`ProcesadorAndroid.cpp` no depende de JNI, así que el escritorio la compila y la prueba. Las 5 pasan con OpenCV 4.14 y con 5.0.

| ID | Qué comprueba | Observado (OpenCV 4.14) |
|---|---|---|
| T40 | 40 fotogramas en RGBA dan la misma salida que `EcoBoceto` con el mismo BGR; la vista Original devuelve la entrada; las 4 vistas miden 640×480 | Diferencia máxima 0 con el núcleo; Original 0; RGBA 640×480 |
| T41 | Parámetros: valores por defecto; tamaño equivocado; normalización. Historial acotado; reinicio al cambiar de pipeline; calibración de siluetas y «Recapturar fondo» | k 12 → 13, mediana 100 → 15, capas −3 → 1, peso 500 → 100; búfer 81 con N = 9 y Δ = 10; 30 recientes; calibración 120 → 115 → recaptura 119 |
| T42 | OpenCL con la RTX: activo, subida y bajada medidas, equivalencia con la CPU. En otro proceso con `OPENCV_OPENCL_DEVICE=disabled`, la ruta UMat cae a la CPU | 20 de 20 con OpenCL; diferencia media 0,0070 (máxima 11); subida 1,59 y bajada 1,21 ms; sin dispositivo: 0 de 20 con OpenCL y diferencia 0 |
| T43 | Errores (vacío, BGR, gris); giro de 640×480 a 480×640; 30 ciclos de crear y liberar alternando CPU y OpenCL | 3 de 3 excepciones controladas; el búfer pasa de 9 a 1 al girar; RAM 511,8 → 511,8 MB (corrida completa, en un solo proceso) |
| T44 | `benchmarkAndroid` escribe md y csv con las 3 configuraciones, el perfil y la equivalencia | 6 de 6 filas (2 pipelines); secciones completas; imágenes generadas |

Las 39 pruebas anteriores siguen pasando sin cambios: **44 de 44** con OpenCV 4.14 y con 5.0. El código nuevo también pasa con ASan + UBSan (sección B de [PRUEBAS.md](PRUEBAS.md)).

### 8.2 Android: pruebas instrumentadas (emulador)

Se ejecutan con `./gradlew connectedDebugAndroidTest`. El resultado está en `resultados/etapa4/emulador/pruebas_instrumentadas_android16.xml`: **9 pasan, 0 fallan**.

| Prueba | Qué comprueba | Tiempo |
|---|---|---|
| `crearYLiberar` | Parámetros por defecto del escritorio por JNI; liberar dos veces; usar después de liberar da `IllegalStateException` | 0,025 s |
| `devuelveRgbaDelMismoTamanoYVistaOriginalExacta` | Salida RGBA del mismo tamaño; tiempos > 0; las 4 vistas; Original y efecto apagado devuelven la entrada exacta | 0,067 s |
| `conservaElHistorialTemporal` | Con 2 capas, Δ = 1 y 50 %: el cuadrado anterior y el actual valen (60 + 255) / 2 ≈ 158 y el fondo 60 | < 0,001 s |
| `normalizaParametrosFueraDeRango` | k 12 → 13, mediana 100 → 15, capas −3 → 1, peso 500 → 100, vista 9 → 3 | 0,12 s |
| `rechazaEntradasInvalidasSinCerrarLaApp` | Arreglo de otro tamaño o nulo; `Mat` gris o vacía; dirección nula; procesador 0. Después sigue funcionando | 0,028 s |
| `openCLSiHayDispositivoYCpuSiNo` | Sin dispositivo, `T_OPENCL = 0` y salida idéntica a la CPU. Con dispositivo, diferencia media ≤ 0,5 (criterio de T28) | 1,84 s |
| `modoSiluetasCalibraYProcesa` | Modo siluetas por JNI | 0,028 s |
| `benchmarkConFotogramasYSinEllos` | Sin fotogramas avisa con una excepción; con 10 fotogramas escribe md y csv | 9,6 s |
| `CicloDeVidaTest.pausaReanudaGiraRecreaYCierra` | Con la cámara virtual: procesa; en pausa no procesa (1,5 s); reanuda; al girar no recrea la actividad y el fotograma pasa a vertical y vuelve a horizontal; al recrear conserva los parámetros; cierra sin fallos | 20,9 s |

### 8.3 Lo que falta validar en un teléfono físico

1. La cámara real: escena, enfoque, resolución elegida y orientación del sensor.
2. El runtime OpenCL del fabricante: `haveOpenCL()`, el dispositivo, la equivalencia con la CPU y qué etapas caen a la CPU (perfil).
3. Los tiempos CPU y OpenCL, el tiempo extremo a extremo y los FPS en un SoC real.
4. El estrangulamiento térmico bajo carga prolongada y la memoria con `dumpsys meminfo`.
5. Las pruebas instrumentadas sobre arm64 (`connectedDebugAndroidTest` con el teléfono conectado).

## 9. Capturas (emulador)

Las capturas son de `adb exec-out screencap` en el emulador (2400×1080) y están en [`resultados/etapa4/emulador/`](../resultados/etapa4/emulador/). La cámara virtual del emulador (`hw.camera.back=emulated`) muestra una escena sintética que se mueve. No hay rostros ni datos personales.

| Archivo | Qué muestra |
|---|---|
| `01_estelas.png` | Vista Estelas con el panel de controles; OpenCL no disponible y explicado; métricas |
| `02_original_y_estelas.png` | Original y estelas lado a lado |
| `03_etapas.png` | Las 9 etapas: original, gris, CLAHE, mediana, bilateral, DoG propio, trazo, boceto y estelas |
| `04_estelas_sin_panel.png` | Estelas a ancho completo: el trazo actual en negro y los ecos en gris |
| `05_siluetas_calibrando.png`, `06_siluetas_lado_a_lado.png` | Modo siluetas: calibración del fondo y resultado |
| `07_vertical.png`, `08_horizontal_otra_vez.png` | Giro a vertical (fotograma de 480×640, panel debajo) y vuelta a horizontal |
| `09_benchmark_en_curso.png`, `10_benchmark_resultado.png` | Benchmark desde el botón: mensaje y tabla de resultados |
| `grafica_registro_emulador.png` | Registro por segundo durante 7,5 minutos; el hueco es el benchmark, con la cámara detenida |

![Vista Estelas en el emulador](../resultados/etapa4/emulador/04_estelas_sin_panel.png)

![Etapas del boceto en el emulador](../resultados/etapa4/emulador/03_etapas.png)

## 10. Instalación y ejecución

### 10.1 Requisitos (una sola vez)

1. **Componentes:** Android Studio, el SDK, el NDK, CMake y el OpenCV Android SDK 4.14, con las versiones de la sección 2.
2. **`android/local.properties`:** este archivo no se versiona. Debe indicar las rutas de cada equipo:
   ```properties
   sdk.dir=/home/<usuario>/Android/Sdk
   opencv.dir=/home/<usuario>/vision-computador/librerias/OpenCV-android-sdk/sdk
   ```
3. **Ajuste del tutorial en `build.gradle` del OpenCV SDK** (línea 145; sección 3.6 del tutorial):
   - cambiar `proguard-android.txt` por `proguard-android-optimize.txt`;
   - AGP 9 rechaza el archivo anterior.

   En este equipo ya está hecho; el original quedó en `build.gradle.orig`.
4. **Alineación del módulo `:opencv`:** la sección 3.5 del tutorial la hace a mano en *Project Structure* (compileSdk 37 y el mismo NDK). Aquí la hace `android/build.gradle.kts`, sin editar el SDK.

### 10.2 Compilar el APK

```bash
cd android
JAVA_HOME=~/aplicaciones/android-studio/jbr ./gradlew assembleDebug
# Desde la Etapa 5 hay un APK por ABI: app-arm64-v8a-debug.apk (teléfono), app-x86_64-debug.apk (emulador)
# y app-universal-debug.apk (las dos ABI; es el app-debug.apk de la Etapa 4)
```

En Android Studio: *File > Open* sobre la carpeta `android/`.

### 10.3 Instalar y abrir

```bash
ADB=~/Android/Sdk/platform-tools/adb
$ADB install -r -g android/app/build/outputs/apk/debug/app-arm64-v8a-debug.apk   # teléfono; -g concede el permiso de cámara
$ADB shell am start -n ups.giiata.estelas/.MainActivity
$ADB logcat -s Estelas                                                  # línea de OpenCL y errores
```

Emulador sin ventana:

```bash
~/Android/Sdk/emulator/emulator -avd estelas_api36 -no-window -no-audio -gpu swiftshader_indirect -camera-back emulated
```

Si se omite `-no-window`, se ve en una ventana.

### 10.4 Pruebas

```bash
cd android && JAVA_HOME=~/aplicaciones/android-studio/jbr ./gradlew connectedDebugAndroidTest   # 9 instrumentadas
cmake -S . -B build && cmake --build build -j8 && (cd build && ctest)                            # 44 de escritorio
```

### 10.5 Validación pendiente con el teléfono

1. **Activar la depuración USB** en el teléfono: *Opciones de desarrollador*.
2. **Conectar con un cable de datos.** Un cable solo de carga no aparece en `lsusb`.
3. **Aceptar la huella RSA** en el teléfono y comprobar la conexión con `adb devices -l`.
4. **Si aparece `no permissions`,** CachyOS necesita reglas udev para Android (paquete `android-udev`). Eso es un cambio del sistema con `sudo` y debe autorizarse antes.
5. **Revisar OpenCL:**
   ```bash
   adb shell cat /vendor/etc/public.libraries.txt
   adb shell ls /vendor/lib64/ | grep -i opencl
   ```
6. **Instalar y abrir** (10.3). Guardar la línea de OpenCL de logcat y capturas de las cuatro vistas.
7. **Ejecutar `./gradlew connectedDebugAndroidTest`** con el teléfono conectado, para las pruebas en arm64.
8. **Benchmark:** ejecutar el botón dos veces, con el teléfono frío y después de la carga prolongada.
9. **Carga prolongada:** dejar la app 10 minutos con CPU y 10 con OpenCL, con el teléfono quieto y la misma escena. Luego bajar los archivos y graficar:
   ```bash
   adb pull /sdcard/Android/data/ups.giiata.estelas/files resultados/etapa4/telefono
   ```
   Para graficar, usar `docs/graficas_etapa4.py`.
10. **Memoria:** `adb shell dumpsys meminfo ups.giiata.estelas` durante la carga.

## 11. Limitaciones

- **Sin teléfono físico todavía.**
  - No hay mediciones de un SoC real, ni de OpenCL en una GPU móvil, ni de temperatura.
  - El emulador valida el camino sin OpenCL.
  - El camino con OpenCL de la misma capa nativa está validado en el escritorio con la RTX (T42), no en una GPU móvil.
- **La escena de la cámara del emulador es sintética:** la calidad visual con una escena real en Android queda por verificar.
- **La latencia extremo a extremo es interna de la app:** no incluye la exposición y el procesamiento del sensor ni la composición de la pantalla. Medir eso exigiría filmar la pantalla con una cámara rápida.
- **La vista de cámara de OpenCV (`JavaCamera2View`) trabaja en la CPU:** convierte YUV a RGBA y copia cada fotograma a un `Bitmap`. En el emulador eso son ~15 ms por fotograma fuera del algoritmo.
- **Fallbacks:**
  - OpenCV no informa en tiempo de ejecución qué llamada cae a la CPU;
  - la condición conocida (mediana > 5) se avisa;
  - las demás se deducen del perfil por etapa (sección 5.3).
- **APK de depuración de 90 MB.** Incluye OpenCV para arm64 (24,6 MB) y x86_64 (60,5 MB, para el emulador). Para un teléfono basta arm64.
- **El `build.gradle` del OpenCV SDK usa la sintaxis Groovy antigua.** Gradle 9.6 avisa que Gradle 10 ya no la aceptará: hará falta un SDK de OpenCV actualizado o ajustar ese archivo.
- **La memoria de la GPU no se mide por proceso** sin root (sección 7).

## 12. Cumplimiento de la guía (tutorial, sección 3)

| Paso del tutorial | Tutorial | Este proyecto | Estado |
|---|---|---|---|
| 3.1 Android Studio | Rabbit 1 en `~/aplicaciones`, comprobar KVM | Rabbit 2 (Patch 2) en `~/aplicaciones`; KVM disponible (`/dev/kvm`, `emulator -accel-check`) | Cumplido, versión más nueva |
| 3.2 Proyecto Native C++ | Java, mínimo API 24, Kotlin DSL, JDK del sistema | Misma estructura, escrita a mano: Java, `minSdk 24`, `build.gradle.kts`. Paquete `ups.giiata.estelas`. JDK: el JBR de Android Studio | Cumplido (JDK distinto, sección 2) |
| 3.3 NDK y CMake | *SDK Tools*: NDK (side by side) y CMake | `sdkmanager`: NDK 30.0.16248370 y CMake 3.22.1 | Cumplido |
| 3.4 Importar OpenCV | `include(":opencv")` con una ruta absoluta en `settings.gradle.kts` | Igual, pero la ruta sale de `opencv.dir` en `local.properties` | Cumplido, sin rutas absolutas en el proyecto |
| 3.5 Alinear versiones | *Project Structure*: compileSdk, build tools y Java iguales | `finalizeDsl` en `build.gradle.kts`: compileSdk 37 y NDK 30. Java 17 en los dos módulos (el que ya usa el SDK de OpenCV) | Cumplido, sin editar a mano |
| 3.6 Dependencia | `implementation(project(":opencv"))` | Igual | Cumplido |
| 3.6 ProGuard | Cambiar a `proguard-android-optimize.txt` en el `build.gradle` de OpenCV | Igual (respaldo `.orig`); sin el cambio, AGP 9 no configura el proyecto | Cumplido |
| 3.7 Manifiesto | `CAMERA`, `camera` y `camera.autofocus` | Igual, más `uses-native-library` para OpenCL y `configChanges` | Cumplido y ampliado |
| 3.8 Interfaz | `JavaCameraView` (Camera1) a pantalla completa | `VistaCamara` (`JavaCamera2View`, Camera2) con métricas y panel de controles | Cumplido con la API Camera2, no la Camera1 obsoleta |
| 3.8 MainActivity | `CameraActivity` + `CvCameraViewListener2`; `OpenCVLoader.initLocal()` y `System.loadLibrary` | Igual. La carga está en `Procesador` y el permiso lo pide `CameraActivity` | Cumplido |
| 3.8 native-lib.cpp | `cv::Mat&` desde `getNativeObjAddr()`, `setUseOpenCL(true)`, log de `useOpenCL()`, `UMat` | Igual: direcciones de `Mat`, `setUseOpenCL` en el hilo de la cámara, log de `haveOpenCL`, `useOpenCL` y dispositivo, pipeline `UMat` del núcleo | Cumplido |
| CMakeLists | `OpenCV_DIR` absoluto, `find_package(OpenCV REQUIRED)`, `${OpenCV_LIBS} android log` | `OpenCV_DIR` desde Gradle; `find_package(OpenCV REQUIRED COMPONENTS opencv_java)`; `${OpenCV_LIBS} android log` | Cumplido. Se enlaza el componente compartido, como los ejemplos oficiales del SDK, para tener una sola copia de OpenCV |

## 13. Cumplimiento de los requisitos de la etapa

| Requisito | Implementación | Evidencia | Estado |
|---|---|---|---|
| App nativa con el núcleo C++, sin algoritmo en Java ni Python | Núcleo compilado desde la carpeta del proyecto | T40 (diferencia 0); `CMakeLists.txt` | Validado |
| JNI: inicializar, convertir, parámetros, procesar, liberar | `native-lib.cpp`, `Procesador.java` | 8 pruebas JNI | Validado en el emulador |
| 1. Cámara en tiempo real | `JavaCamera2View`, 640×480 | Capturas, `CicloDeVidaTest` | Validado en el emulador; teléfono pendiente |
| 2. Original vs estelas | Vista «Original \| Estelas» | Captura 02 | Validado |
| 3. Etapas intermedias | Vista «Etapas del boceto» (9 celdas) | Captura 03, T40 | Validado |
| 4. Eco o siluetas | Modo siluetas (`GeneradorEstelas`, CPU) | Capturas 05–06, T41 | Validado |
| 5. Ecos, separación, transparencia | Capas, Δ, peso actual | T41, `conservaElHistorialTemporal` | Validado |
| 6. Kernel DoG | 3–31, impar | `normalizaParametrosFueraDeRango` | Validado |
| 7. Filtros y parámetros | CLAHE, mediana, bilateral, dilatación, trazo, color, efecto, boceto | Capturas | Validado |
| 8. CPU u OpenCL | Interruptor habilitado solo con dispositivo | T42, logcat | Validado sin dispositivo en Android; con dispositivo solo en el escritorio |
| 9. ms, FPS y memoria | Métricas y registro por segundo | Capturas, `registro_*.csv` | Validado en el emulador |
| 10. Pausa, reanudación, giro y cierre sin bloquear | Hilo de la cámara, `configChanges`, `onSaveInstanceState`, `synchronized` | `CicloDeVidaTest`, capturas 07–08 | Validado en el emulador |
| OpenCL: detectar, fallback, no suponer | `describirOpenCL`, `openCLDisponible`, etiqueta según `useOpenCL()` | Sección 5, T42 | Validado sin dispositivo; teléfono pendiente |
| Benchmark compatible con el escritorio | `medirPipeline` y `compararPipelines`, calentamiento aparte, registro térmico | Sección 6, T44 | Validado en el emulador; teléfono pendiente |
| Pruebas | 44 de escritorio y 9 instrumentadas | Sección 8 | Validado |
| APK de depuración | `app-debug.apk` (arm64-v8a y x86_64) | `resultados/etapa4/apk_contenido.txt` | Generado; en teléfono, pendiente |
