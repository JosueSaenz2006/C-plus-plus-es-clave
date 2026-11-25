# Guía de demostración en vivo: escritorio y Android

> Índice: [README.md](README.md) · Preguntas: [BANCO_PREGUNTAS_SUSTENTACION.md](BANCO_PREGUNTAS_SUSTENTACION.md)

Protocolo para la demostración de la Parte I.

- **Qué está verificado:** el escritorio está verificado con la RTX 3060.
- **Qué está probado en el teléfono:** Eco Boceto 1.2 y 1.3 funcionan en CPU. En la variante experimental, la Xclipse 540 ejecutó un kernel OpenCL con 256/256 resultados correctos. [Reproducción](evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md).
- **Qué falta:** el portátil **no tiene cámara hoy** (no existe `/dev/video*`): el escritorio necesita una webcam o el video de respaldo. Con ese teléfono no se puede mostrar la comparación CPU/OpenCL en el móvil.
- **Fecha:** la de la demostración no está confirmada.
- **Rutas:** todos los comandos se ejecutan desde la carpeta del proyecto.

## 0. Antes de la demostración (el día anterior)

| Comprobación | Comando o acción | Resultado esperado |
|---|---|---|
| Compilación y pruebas | `cmake -S . -B build && cmake --build build -j8 && (cd build && ctest)` | 45 de 45 |
| Cámara del portátil | `ls /dev/video*` | Al menos un `/dev/videoN`. Si no hay, llevar una webcam USB o usar el video de respaldo (sección 2.4) |
| GPU NVIDIA | `nvidia-smi` | RTX 3060 visible |
| APK del teléfono | `cd android && JAVA_HOME=~/aplicaciones/android-studio/jbr ./gradlew assembleDebug` | `app-arm64-v8a-debug.apk` (~28 MB) |
| Teléfono | Depuración USB activada; cable **de datos**; huella RSA aceptada; `~/Android/Sdk/platform-tools/adb devices -l` | El teléfono aparece como `device`. Si dice `no permissions`, CachyOS necesita reglas udev, que requieren `sudo` y autorización |
| Energía | Cargador del portátil conectado; teléfono cargado | El portátil sin cargador puede bajar la frecuencia de la GPU |
| Videos de respaldo | `~/vision-computador/librerias/src/opencv/samples/data/vtest.avi` y un video propio de una escena real | Existen |

## 1. Guion de la demostración

La guía no fija una duración. Esta es una propuesta:
1. **Escritorio** (~5 min): CPU frente a OpenCL, saturación y VTK.
2. **Android** (~3 min).
3. **Preguntas.**

### 1.1 Escritorio: el efecto y los filtros

```bash
# Con la cámara (índice 0) y con la NVIDIA procesando y dibujando (PRIME):
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin 0
```

1. **Mostrar la vista 3D (plano) y la ventana `Controles`.** Activar la barrita `Depuracion` para ver las etapas.
2. **Apagar y encender cada filtro** con su barrita (CLAHE 0, Mediana 1, Bilateral 0, Morfologia 1) y explicar qué aporta cada uno (banco de preguntas, sección B).
3. **Kernel DoG:**
   - mover `Kernel DoG` (3 → 31): trazo más grueso y más cálculo;
   - mover `Peso DoG` (10 → 30): más trazos de bordes débiles.

   Explicar que el umbral efectivo es τ/g.
4. **Tecla `r`:** preset de referencia (5 capas, pesos iguales, sin boceto). Luego `Boceto` = 1.

### 1.2 Escritorio: CPU frente a OpenCL y saturación

1. **En otra terminal**, a la vista del profesor:
   ```bash
   nvidia-smi --query-gpu=pstate,utilization.gpu,clocks.sm,memory.used,pcie.link.gen.gpucurrent --format=csv -l 1
   ```
2. **Con `OpenCL` = 0 (CPU),** leer en pantalla los ms del pipeline. El uso de la GPU queda cerca de 0 %.
3. **Pasar `OpenCL` = 1.** El primer fotograma tarda más porque se compilan los kernels (JIT): esperar unos segundos. En pantalla aparece «subida + núcleo + bajada». En `nvidia-smi` suben el uso, la memoria y el estado P0.
4. **Saturar:** `Kernel DoG` = 31 y `Bilateral` = 25.
   - Con OpenCL el tiempo apenas cambia.
   - Volviendo a `OpenCL` = 0, la CPU se dispara.
5. **Pulsar `b`** con la ventana `Controles` enfocada: compara en pantalla CPU con IPP, CPU sin IPP y OpenCL sobre los últimos 10 fotogramas.
6. **Si la mediana está en 7 o más,** la pantalla avisa que esa etapa corre en la CPU.

Cifras de referencia **medidas** (benchmark de la Etapa 2, 640×480; en vivo varían con la escena y la cámara):

| Configuración | CPU sin IPP | OpenCL |
|---|---|---|
| Por defecto | 9,56 ms | 1,43 ms (6,7×) |
| k = 31, d = 25 | 26,48 ms | 1,89 ms (14,0×) |

### 1.3 Escritorio: VTK

```bash
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin 0 --opencl --objeto prisma --giro 30
```

1. **El prisma gira con el video como textura.** Con el ratón: girar (botón izquierdo), acercar (rueda) y desplazar (botón central).
2. **Explicar** las poses [R|t] de las caras, la cámara pinhole (f = (H/2)/tan 15°) y las coordenadas de textura (banco de preguntas, sección F).
3. **Si el profesor pregunta por qué PRIME:** sin esas variables dibuja la Intel y la NVIDIA baja de energía. El pipeline pasa de 2,5 a 13 ms (25 frente a 72 FPS reales, Etapa 3).

### 1.4 Android: en un teléfono físico

```bash
ADB=~/Android/Sdk/platform-tools/adb
$ADB shell cat /vendor/etc/public.libraries.txt | grep -i opencl      # ¿el fabricante expone OpenCL a las apps?
$ADB install -r -g android/app/build/outputs/apk/debug/app-arm64-v8a-debug.apk
$ADB logcat -c && $ADB shell am start -n ups.giiata.estelas/.MainActivity
$ADB logcat -s Estelas:I     # línea "cv::ocl::haveOpenCL()=… useOpenCL()=… | dispositivo"
```

1. **Pantalla principal (Eco Boceto):** abre directamente en el efecto. Alternar «Original» y «Eco Boceto», mover «Estelas» y volver al preset con ↺. Señalar «● EN DIRECTO» y el indicador «FPS · backend».
2. **Panel avanzado (ícono de ajustes):** vistas «Original | Estelas» y «Etapas del boceto», y los mismos controles del escritorio, incluido el peso del kernel DoG.
3. **Interruptor OpenCL:**
   - **Si está habilitado,** alternar CPU y OpenCL y comparar los ms.
   - **Si la biblioteca es la estable:** mostrar el fallback a CPU. **Con la variante experimental:** mostrar el selector manual, el dispositivo y la tabla §9.8. CPU sigue como opción inicial.
4. **Métricas** (tocar el indicador compacto: sección «Rendimiento» del panel): ms por parte, JNI, extremo a extremo, FPS, CPU del proceso (% de un núcleo y del total), RAM y estado térmico.
5. **Botón «Benchmark CPU vs OpenCL»:** tarda 1–3 minutos y muestra la tabla.
6. **Girar el teléfono:** la app no se reinicia y el eco empieza de nuevo con el fotograma girado.
7. **Botón de cámara (1.3),** junto a ↺: cambiar entre la trasera y la frontal. EN DIRECTO se apaga y vuelve cuando llegan los fotogramas de la cámara nueva; las estelas empiezan de cero y los parámetros se conservan. La frontal se ve en espejo.

Cifras de referencia **medidas** en el Galaxy A56 (CPU, en vertical, 480×640; en vivo varían con la escena y la orientación):

| Registro | FPS en pantalla | Nativo |
|---|---|---|
| 1.2, cámara trasera, 13,4 min | 29,7 | 21,0 ms |
| 1.3 inicial, cámara trasera | 29,4 | 20,1 ms |
| 1.3 inicial, cámara frontal | 23,8 | 22,8 ms |

En la comprobación en horizontal (640×480, 155 s, otra escena e iluminación, no comparable directamente con las filas anteriores) del APK 1.3 final: trasera 24,1 FPS (22,2 ms nativo) y frontal 23,8 FPS (24,7 ms nativo).

### 1.5 Android en el emulador (solo si no hay teléfono, **rotulado como emulador**)

```bash
~/Android/Sdk/emulator/emulator -avd estelas_api36 -camera-back emulated &     # con ventana
$ADB install -r -g android/app/build/outputs/apk/debug/app-x86_64-debug.apk
```

Aclarar en voz alta:
- es un emulador sobre la CPU del portátil, sin OpenCL;
- muestra el funcionamiento de la app y el fallback, no el rendimiento de un teléfono.

## 2. Evidencia que hay que guardar durante y después

| Qué | Comando |
|---|---|
| Video de la pantalla del teléfono | `$ADB shell screenrecord --time-limit 180 /sdcard/demo.mp4` y luego `$ADB pull /sdcard/demo.mp4 resultados/etapa5/telefono/` |
| Registros, benchmark y CSV de la app | `$ADB pull /sdcard/Android/data/ups.giiata.estelas/files resultados/etapa5/telefono/` |
| Memoria según Android | `$ADB shell dumpsys meminfo ups.giiata.estelas > resultados/etapa5/telefono/meminfo.txt` |
| Pruebas instrumentadas en arm64 | `cd android && JAVA_HOME=~/aplicaciones/android-studio/jbr ./gradlew connectedDebugAndroidTest` (31/31 pruebas en el emulador; no se ejecutaron en el A56, donde solo se instaló Eco Boceto) |
| Gráfica de carga prolongada | 10 minutos con CPU y 10 con OpenCL en la variante experimental, con el teléfono quieto; luego `python docs/graficas_etapa4.py registro.csv grafica.png "Teléfono <modelo>"` |
| Escritorio | Grabar con OBS la pantalla y la terminal de `nvidia-smi` |

### 2.4 Plan B

| Problema | Qué hacer |
|---|---|
| No hay cámara en el escritorio | `./build/vision.bin VIDEO --opencl` con un video real grabado antes. Decir que es un archivo |
| VTK va lento | Comprobar que se lanzó con PRIME |
| El teléfono no tiene OpenCL (caso del Galaxy A56) | Mostrar el fallback y la línea de logcat. La comparación CPU/GPU se muestra en el escritorio |
| `adb` no ve el teléfono | Cable de datos, depuración USB y huella RSA. `no permissions` → reglas udev (con autorización) |
| El primer fotograma OpenCL es lento | Es la compilación de los kernels: mostrar los ms después de unos segundos |
| El teléfono se calienta | Medir primero y mantenerlo sin funda; registrar el estado térmico que muestra la app |
