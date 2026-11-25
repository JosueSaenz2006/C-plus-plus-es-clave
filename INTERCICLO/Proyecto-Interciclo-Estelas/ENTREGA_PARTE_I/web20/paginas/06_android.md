# Aplicación Android (emulador y teléfono físico)

### 8.4 Aplicación Android con JNI

- **Flujo:**
  - `JavaCamera2View` (Camera2) entrega cada fotograma en el hilo de la cámara, nunca en el principal;
  - `MainActivity.onCameraFrame` llama a `Procesador.procesar` (`native`), que pasa las direcciones de las `cv::Mat` y un `int[]` con 17 parámetros;
  - en C++, `ProcesadorAndroid` convierte RGBA → BGR, elige el pipeline y llama a `EcoBocetoT<Mat|UMat>`, el mismo archivo del escritorio;
  - por último compone la vista pedida (estelas, original, original | estelas o las 9 etapas) y la devuelve en RGBA.
- **Errores:** cualquier excepción de C++ vuelve a Java como excepción, sin cerrar la app.
- **OpenCL:**
  - se comprueban `haveOpenCL()`, `useOpenCL()` y el dispositivo, y se escribe en logcat;
  - el interruptor solo se habilita si hay un dispositivo;
  - la etiqueta «OpenCL (UMat)» aparece solo si `useOpenCL()` fue verdadero en el hilo de la cámara;
  - el manifiesto declara `libOpenCL.so` como librería nativa opcional.
- **Métricas por segundo:**
  - tiempos nativos;
  - cruce JNI;
  - extremo a extremo (de la entrega de la cámara al dibujo);
  - FPS en pantalla;
  - RAM;
  - **CPU del proceso:** tiempo de CPU de todos sus hilos dividido por el tiempo real, en % de un núcleo y en % de todos los núcleos;
  - estado térmico de Android.

  Todo se guarda en un CSV.
- **Interfaz Eco Boceto (versión 1.2):**
  - la cámara ocupa la pantalla; abajo están Original / Eco Boceto, la cantidad de estelas y ↺, que vuelve al preset validado;
  - arriba, «EN DIRECTO» (solo si llegan y se procesan fotogramas) y el FPS con el backend que de verdad procesó;
  - todo lo técnico va en un panel avanzado;
  - detalle, capturas del emulador y resultados del teléfono en `docs/APP_ECO_BOCETO.md`.
- **Versión 1.3: cambio de cámara.**
  - Un botón junto a ↺ alterna entre la cámara trasera y la frontal; solo aparece si el teléfono tiene las dos. Usa `setCameraIndex` con `CAMERA_ID_BACK` y `CAMERA_ID_FRONT` de OpenCV 4.14, crea un procesador nativo nuevo (el eco empieza vacío) y conserva los parámetros del efecto. La frontal se ve en espejo.
  - **Recuperación ante fallos de cámara:** si, con el permiso concedido, no llegan fotogramas en 8 s (el cambio tarda unos 4 s en el A56), la app avisa y prueba una sola vez la otra cámara (tras un cambio, la anterior). Si tampoco responde, muestra un aviso fijo en lugar de una pantalla negra. No reintenta en bucle, se cancela al pausar, la falta de permiso no se toma como avería y los parámetros del efecto se conservan.
  - **Barra superior:** en vertical, en el A56, el ícono de ajustes quedaba cortado en el borde derecho (se ve en las capturas de la 1.2). Ahora el indicador de FPS se recorta con «…» si falta espacio y los botones conservan su tamaño. Una prueba instrumentada en el emulador lo comprueba en vertical y en horizontal.
- **APK** (paquete `ups.giiata.estelas`, versión `1.3-eco-boceto`, `versionCode` 4, permiso único `CAMERA`, firma de depuración válida):
  - uno por ABI: `app-arm64-v8a-debug.apk` (27 716 802 bytes, SHA-256 `78abac0d…12f0fc6d`) para el teléfono (las versiones 1.2 y 1.3 se probaron en un Samsung Galaxy A56, sección 9.6) y `app-x86_64-debug.apk` (63 535 673 bytes) solo para el emulador;
  - además, el universal con las dos (90,0 MB).

### 9.6 Android: resultados en el emulador y en un teléfono físico

Tres orígenes que no se mezclan: el **emulador** (tabla 8, figuras 12 y 13), la **secuencia sintética** procesada por la capa nativa en la prueba automática de movimiento (tabla 9) y el **teléfono físico Samsung Galaxy A56** en tres sesiones independientes —Eco Boceto 1.2, Eco Boceto 1.3 inicial y Eco Boceto 1.3 final— (tabla 8b), que tampoco se comparan directamente cuando cambian orientación, iluminación o escena.

**Emulador** (Android 16 x86_64). Corre sobre la CPU del portátil (KVM, 4 vCPU) y **no tiene OpenCL**. Estas cifras muestran que la app y su medición funcionan, **no** el rendimiento de un teléfono.

*Tabla 8. Resultados en el **EMULADOR** (no en un teléfono).*

| Medición | Valor | Fuente |
|---|---|---|
| OpenCL | `haveOpenCL()=0`: «no disponible». Interruptor desactivado y fallback a CPU con salida idéntica (diferencia 0) | `resultados/etapa4/emulador/logcat_estelas.txt` |
| Benchmark de la app, 640×480, CPU | 18,28 ms (p95 35,34) | `resultados/etapa4/emulador/benchmark_20261121_151739/` |
| Benchmark de la app, 1280×720, CPU | 58,98 ms (p95 71,13) | Ídem |
| En vivo con la app 1.0, vista Estelas, 640×480 (medianas) | 23,6 FPS en pantalla; nativo 26,4 ms; JNI 26,5 ms; extremo a extremo 41,5 ms; RAM 266 MB | `resultados/etapa4/emulador/registro_20261121_151525.csv` |
| En vivo con la app 1.1-etapa5, vista Estelas, 640×480 (medianas de 149 s, sin los 3 primeros de arranque) | 21,9 FPS en pantalla; nativo 28,0 ms; JNI 28,0 ms; extremo a extremo 44,2 ms; RAM 240 MB; **CPU del proceso 120 % de un núcleo = 30 % de los 4 vCPU** | `resultados/etapa5/emulador/registro_20261121_165730.csv`, `grafica_registro_cpu_emulador.png`, `01_estelas_cpu.png` |
| Peso del kernel en la app | Con g ≈ 3,1 aparecen trazos de bordes más débiles y ecos más marcados. En la prueba instrumentada, la tinta media sube de 4,30 a 4,93 con g = 3 | `resultados/etapa5/emulador/03_control_peso_dog_30.png`, `logcat_pruebas.txt` |

**Lectura:**
- el cruce JNI cuesta menos de 0,1 ms (diferencia entre las medianas de JNI y del código nativo);
- unos 15 ms del camino extremo a extremo quedan fuera del código nativo medido: la conversión YUV → RGBA de la cámara, la copia al `Bitmap` y el dibujo en Java (no se midieron por separado);
- el emulador no simula calor.

![App Android en el emulador](../../figuras/emulador_03_etapas.png)

*Figura 12. **EMULADOR** (Android 16 x86_64, sin OpenCL, cámara virtual): vista «Etapas» con los 9 pasos del boceto. No es una captura de un teléfono. Fuente: `resultados/etapa4/emulador/03_etapas.png`.*

![Registro de la app en el emulador](../../figuras/emulador_grafica_registro_cpu_emulador.png)

*Figura 13. **EMULADOR**: FPS en pantalla, ms por fotograma (nativo y extremo a extremo), estado térmico y % de CPU del proceso durante los 155 s del registro de la app 1.1-etapa5; la tabla 8 descarta los 3 primeros segundos. Fuente: `resultados/etapa5/emulador/registro_20261121_165730.csv`, gráfica de `docs/graficas_etapa4.py`.*

**Teléfono físico: Samsung Galaxy A56.**
- **Equipo:** SM-A566E con Android 17 (SDK 37), arm64-v8a, Exynos 1580 y GPU Xclipse 540.
- **Cómo se probó:** el 24 de noviembre de 2026, por depuración USB, instalando solo Eco Boceto. El permiso de cámara lo dio el estudiante. Se registraron tres sesiones distintas (Eco Boceto 1.2 en vertical, Eco Boceto 1.3 inicial en vertical y Eco Boceto 1.3 final en horizontal), detalladas en [`telefono_fisico/README.md`](../../evidencias/resultados/app_eco_boceto/telefono_fisico/README.md) y [`telefono_fisico_1.3/README.md`](../../evidencias/resultados/app_eco_boceto/telefono_fisico_1.3/README.md).
- **OpenCL en los APK históricos 1.2 y 1.3:** Samsung publica la biblioteca y la app la declara. La biblioteca OpenCV del APK estable se compiló sin OpenCL. Estas sesiones se hicieron en CPU. La comparación posterior está en §9.8.

*Tabla 8b. Resultados en el **TELÉFONO** Samsung Galaxy A56, solo en la CPU (sesiones con orientación, iluminación y escena distintas; no comparables directamente entre sí).*

| Medición | Valor | Fuente |
|---|---|---|
| Funcionamiento de la 1.2 | Instalación, permiso de cámara, cámara en tiempo real, EN DIRECTO, Original / Eco Boceto, estelas de 0 a 8, ↺, panel avanzado, ayuda y Atrás | `resultados/app_eco_boceto/telefono_fisico/README.md` |
| Benchmark de la app 1.2, 640×480 | 18,45 ms (p95 18,99), unos 54 FPS de procesamiento | `resultados/app_eco_boceto/telefono_fisico/benchmark_20261124_190021/` |
| Benchmark de la app 1.2, 1280×720 | 51,73 ms (p95 54,03), 19,6 FPS de procesamiento | Ídem |
| Benchmark de la app 1.2, 640×480 a ritmo de 30 FPS | 21,45 ms (p95 24,29) | Ídem |
| En vivo con la app 1.2, 480×640 (medianas de 13,4 min, 779 filas) | 29,7 FPS en pantalla; nativo 21,0 ms; extremo a extremo 32,7 ms; RAM 271 MB (máximo 299); CPU del proceso 264 % de un núcleo (el teléfono tiene 8) | `resultados/app_eco_boceto/telefono_fisico/registro_20261124_185633.csv` |
| Calor durante ese registro (1.2) | Estado térmico informado por Android: máximo «leve». Temperatura de la batería, medida por la app: de 31,4 a 33,7 °C | Ídem |
| En vivo con la app 1.3 inicial, cámara trasera, 480×640 | 29,4 FPS en pantalla; nativo 20,1 ms; extremo a extremo 29,9 ms; RAM 241 MB; CPU 225 % de un núcleo | `resultados/app_eco_boceto/telefono_fisico_1.3/registro_20261124_191811.csv` (15 cambios de cámara; se descartan los 3 s posteriores a cada uno) |
| En vivo con la app 1.3 inicial, cámara frontal, 480×640 | 23,8 FPS en pantalla; nativo 22,8 ms; extremo a extremo 33,0 ms; RAM 232 MB; CPU 203 % de un núcleo | Ídem |
| Cambio de cámara (1.3 inicial) | 10 cambios seguidos: EN DIRECTO 10 de 10; memoria PSS de 210,4 a 202,5 MB (no se acumula); 0 cierres. En la sesión, RAM entre 211 y 264 MB y estado térmico «ninguno» | `resultados/app_eco_boceto/telefono_fisico_1.3/README.md` |
| Comprobaciones visuales (1.3 inicial) | Espejo de la frontal correcto; estelas siguiendo los movimientos con ambas cámaras; orientación vertical y horizontal correctas con ambas; visibilidad y funcionamiento del ícono de ajustes. **Verificado personalmente a simple vista por el estudiante** el 24 de noviembre de 2026 con la 1.3 previa a las últimas correcciones, sin grabaciones ni capturas de su imagen (no es una prueba instrumentada) | Declaración del estudiante |
| APK 1.3 final (`78abac0d…12f0fc6d`), 155 s a 640×480 en horizontal | Trasera: 24,1 FPS en pantalla; nativo 22,2 ms; extremo a extremo 31,6 ms; RAM 231 MB. Frontal: 23,8 FPS; nativo 24,7 ms; extremo a extremo 34,4 ms; RAM 240 MB. Estado térmico «ninguno». 4 cambios manuales de cámara confirmados por CSV sin recuperaciones automáticas falsas; EN DIRECTO volvió aproximadamente a los 2,4 s; barra superior entera en horizontal (inspección visual en vertical del APK final en el A56 pendiente) | `resultados/app_eco_boceto/telefono_fisico_1.3/registro_20261124_195314.csv` y `README.md` |

**Lectura:**
- en vertical a 480×640 con la cámara trasera (1.2 y 1.3 inicial), la CPU del teléfono mantiene unos 30 FPS en pantalla: el procesamiento nativo (20–21 ms) cabe en los 33 ms de un fotograma a 30 FPS;
- en la 1.3 inicial la frontal da menos FPS (23,8 frente a 29,4) con un tiempo nativo parecido; la causa no está medida, y la sesión breve en horizontal del APK 1.3 final (24,1 y 23,8 FPS) tiene otra orientación, luz y escena, por lo que no se compara como si tuviera condiciones idénticas;
- el estado térmico no pasó de «leve» en los 13,4 min de la 1.2 y fue «ninguno» en las dos sesiones de la 1.3.

### 9.8 OpenCL móvil en el Galaxy A56, variante experimental

El APK estable lleva una biblioteca OpenCV 4.14 compilada sin OpenCL. La variante experimental, instalada con un identificador distinto y compilada con `WITH_OPENCL=ON`, carga la biblioteca pública de Samsung. `haveOpenCL()` y `useOpenCL()` devolvieron verdadero. Un kernel explícito en la **Samsung Xclipse 540, OpenCL 3.0** devolvió **256/256** valores exactos desde la app. La sonda independiente corroboró el runtime. La CPU permanece como opción inicial y el panel permite seleccionar OpenCL manualmente.

*Tabla 9b. Comparaciones pareadas en el Galaxy A56. 60 fotogramas medidos por ruta con la misma secuencia sintética, tras calentamiento y con `cv::ocl::finish()` entre fases. El cociente usa las medianas totales CPU/OpenCL.*

| Resolución | Ajuste | CPU mediana ms | OpenCL mediana ms | CPU p95 ms | OpenCL p95 ms | CPU FPS | OpenCL FPS | CPU/OpenCL mediana |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 640×480 | Preset | 18,32 | 72,70 | 21,54 | 82,38 | 53,16 | 14,82 | 0,25× |
| 640×480 | DoG 31 | 19,58 | 94,47 | 21,40 | 97,87 | 50,59 | 10,77 | 0,21× |
| 640×480 | Bilateral 25 | 63,09 | 58,26 | 69,47 | 62,34 | 15,99 | 17,49 | 1,08× |
| 640×480 | Mediana 7 | 17,92 | 50,54 | 19,71 | 74,92 | 55,47 | 18,53 | 0,35× |
| 1280×720 | Preset | 47,40 | 87,96 | 49,57 | 123,44 | 21,08 | 10,99 | 0,54× |
| 1280×720 | DoG 31 | 51,55 | 91,87 | 53,07 | 103,66 | 19,35 | 11,04 | 0,56× |
| 1280×720 | Bilateral 25 | 128,03 | 54,33 | 147,54 | 73,56 | 7,60 | 17,89 | 2,36× |
| 1280×720 | Mediana 7 | 49,33 | 109,66 | 53,44 | 138,48 | 20,06 | 9,09 | 0,45× |

El bilateral 25 dio **1,08×** a 640×480 y **2,36×** a 1280×720. La CPU obtuvo menor latencia en los otros seis casos. El **MAE fue de 0,000728 a 0,001282 niveles** y el **PSNR de 75,01 a 77,73 dB**. El CSV incluye subida, núcleo, bajada, p95, RAM y núcleos de CPU equivalentes. El estado térmico de Android fue 0 antes y después de los pares.

Los **FPS de procesamiento** se calculan como 1000 dividido por el tiempo medio por fotograma sintético en ms. Los **FPS de presentación** se registran en la vista previa e incluyen la cámara, el procesamiento y el dibujo. Con la trasera y el preset se registraron **29,5/14,3 FPS** CPU/OpenCL a 480×640 y **17,5/13,7 FPS** a 1280×720, en muestras en vivo independientes. La mediana 7 cae a CPU dentro de la ruta UMat. Los **4096 MB** son memoria global informada por la API de la GPU integrada con memoria compartida y no prueban VRAM dedicada.

[Diagnóstico y reproducción](../../evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md) · [Kernel OpenCL](../../evidencias/resultados/app_eco_boceto/opencl_android_experimental/prueba_kernel_opencv.txt) · [CSV con los ocho pares](../../evidencias/resultados/app_eco_boceto/opencl_android_experimental/benchmark_sintetico.csv) · [FPS de cámara](../../evidencias/resultados/app_eco_boceto/opencl_android_experimental/camaras_directo.txt)

