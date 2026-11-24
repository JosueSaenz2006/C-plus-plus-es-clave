# Aplicación Android (validada solo en el emulador)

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
  - detalle y capturas del emulador en `docs/APP_ECO_BOCETO.md`.
- **APK:**
  - uno por ABI: `app-arm64-v8a-debug.apk` (27,7 MB) para el teléfono (compilado, sin validar en un dispositivo) y `app-x86_64-debug.apk` (63,5 MB) solo para el emulador;
  - además, el universal con las dos (90,0 MB).

### 9.6 Android: resultados en el emulador (no en un teléfono)

Emulador de Android 16 x86_64. Corre sobre la CPU del portátil (KVM, 4 vCPU) y **no tiene OpenCL**. Estas cifras muestran que la app y su medición funcionan, **no** el rendimiento de un teléfono.

*Tabla 8. Resultados en el **EMULADOR** (no en un teléfono).*

| Medición | Valor | Fuente |
|---|---|---|
| OpenCL | `haveOpenCL()=0`: «no disponible». Interruptor desactivado y fallback a CPU con salida idéntica (diferencia 0) | `resultados/etapa4/emulador/logcat_estelas.txt` |
| Benchmark de la app, 640×480, CPU | 18,28 ms (p95 35,34) | `resultados/etapa4/emulador/benchmark_20261121_151739/` |
| Benchmark de la app, 1280×720, CPU | 58,98 ms (p95 71,13) | Ídem |
| En vivo con la app 1.0, vista Estelas, 640×480 (medianas) | 23,6 FPS en pantalla; nativo 26,4 ms; JNI 26,5 ms; extremo a extremo 41,5 ms; RAM 266 MB | `resultados/etapa4/emulador/registro_20261121_151525.csv` |
| En vivo con la app 1.1-etapa5, vista Estelas, 640×480 (medianas de 149 s, sin los 3 primeros de arranque) | 21,9 FPS en pantalla; nativo 28,0 ms; JNI 28,0 ms; extremo a extremo 44,2 ms; RAM 240 MB; **CPU del proceso 120 % de un núcleo = 30 % de los 4 vCPU** | `resultados/etapa5/emulador/registro_20261121_165730.csv`, `grafica_registro_cpu_emulador.png`, `01_estelas_cpu.png` |
| Peso del kernel en la app | Con g ≈ 3,1 aparecen trazos de bordes más débiles y ecos más marcados. En la prueba instrumentada, la tinta media sube de 4,30 a 4,93 con g = 3 | `resultados/etapa5/emulador/03_control_peso_dog_30.png`, `logcat_pruebas.txt` |
| Teléfono físico: CPU, OpenCL, temperatura | **[PENDIENTE: teléfono]** | — |

**Lectura:**
- el cruce JNI cuesta menos de 0,1 ms (diferencia entre las medianas de JNI y del código nativo);
- unos 15 ms del camino extremo a extremo quedan fuera del código nativo medido: la conversión YUV → RGBA de la cámara, la copia al `Bitmap` y el dibujo en Java (no se midieron por separado);
- el emulador no simula calor.

![App Android en el emulador](../../figuras/emulador_03_etapas.png)

*Figura 12. **EMULADOR** (Android 16 x86_64, sin OpenCL, cámara virtual): vista «Etapas» con los 9 pasos del boceto. No es una captura de un teléfono. Fuente: `resultados/etapa4/emulador/03_etapas.png`.*

![Registro de la app en el emulador](../../figuras/emulador_grafica_registro_cpu_emulador.png)

*Figura 13. **EMULADOR**: FPS en pantalla, ms por fotograma (nativo y extremo a extremo), estado térmico y % de CPU del proceso durante los 155 s del registro de la app 1.1-etapa5; la tabla 8 descarta los 3 primeros segundos. Fuente: `resultados/etapa5/emulador/registro_20261121_165730.csv`, gráfica de `docs/graficas_etapa4.py`.*

