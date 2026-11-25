# Guion Final para Grabación del Video-Blog en Inglés — Eco Boceto 1.3 (Parte I)

> **Base revisada:** `docs/entrega/VIDEO_GUION_EN.md`, `docs/entrega/VIDEO_GUION_ES.md`, `docs/entrega/STORYBOARD_EN.md`, `PRODUCCION_VIDEO/escenas.json` y `PRODUCCION_VIDEO/GRABACION.md`.
> **Duración estimada:** ~8 minutos (~1 035 palabras a ritmo pausado de ~130 palabras por minuto).
> **Regla de congelación:** usar directamente el binario congelado `./build/vision.bin` y `PRODUCCION_VIDEO/entrada/vtest_x8.mp4` ya existentes. **NO recompilar.**

---

## 0. Revisión del guion anterior y ajustes aplicados

Al auditar `VIDEO_GUION_EN.md` y `PRODUCCION_VIDEO/GRABACION.md` contra las evidencias primarias en disco, se introdujeron **4 ajustes de rigor**:

1. **Sin recompilación previa:** `GRABACION.md` sugería `cmake --fresh && cmake --build`. Como Eco Boceto 1.3 está congelado y `./build/vision.bin` (`2026-11-21 17:07`) junto con `PRODUCCION_VIDEO/entrada/vtest_x8.mp4` ya existen, se ejecuta el binario congelado directamente.
2. **Transparencia en pruebas (S7):** el borrador decía *"45/45 desktop tests and 31/31 Android tests"*. Aquí se precisa **"45 desktop tests with OpenCV 4.14 and 31 instrumented tests on the Android emulator"** para no insinuar que las pruebas instrumentadas corrieron en el teléfono físico ni atribuir evidencia primaria a pruebas solo documentadas (OpenCV 5.0 o ASan+UBSan).
3. **Precisión en cifras del Galaxy A56 (S6):** se precisan los valores verificados en disco (**29.7 FPS** y **21.0 ms** en la sesión sostenida de 13,4 min de 1.2 con cámara trasera, y en 1.3 **29.4 FPS** trasera / **23.8 FPS** frontal), dejando clarísimo que el metraje mostrado corresponde al **emulador Android** y a la **secuencia sintética**.
4. **Declaración de IA coherente con §14 del informe (S7):** incluye a *Claude Code* (desarrollo) y nota para que el estudiante confirme si menciona también *Antigravity* (cierre documental) u otras herramientas propias antes de grabar.

---

## Preparación rápida antes de grabar (una sola vez)

1. **Privacidad:** activar «No molestar» en KDE, cerrar navegador/correo/explorador, grabar **ventanas** (no pantalla completa) y no usar jamás `02_vista_original.png`.
2. **Terminal limpia (en la carpeta `Proyecto-Interciclo-Estelas`):**
   ```bash
   bash
   export PS1='$ '
   VIDEO=PRODUCCION_VIDEO/entrada/vtest_x8.mp4
   ```
3. **OBS Studio (`obs`, SIN `prime-run`):** 1920×1080, 30 FPS, formato `.mkv`, codificador **NVIDIA NVENC H.264 (CQP 20, P5)**, micrófono silenciado durante las tomas de pantalla, guardar en `PRODUCCION_VIDEO/grabaciones/`.
4. **Narración de voz (por sección, en inglés):**
   ```bash
   mkdir -p PRODUCCION_VIDEO/narracion
   pw-record --rate 48000 --channels 1 PRODUCCION_VIDEO/narracion/S1.wav   # Ctrl+C al terminar; repetir S1..S7
   ```
5. **Ensamblado final (tras añadir tu nombre en `"autores"` dentro de `PRODUCCION_VIDEO/escenas.json`):**
   ```bash
   cd PRODUCCION_VIDEO
   ~/vision-computador/python/.venv/bin/python construir_video.py
   ```

---

## T0 — Portada (0:00–0:04 · 4 s)

- **Qué mostrar:** tarjeta automática generada por `construir_video.py` (*"Temporal sketch trails with a custom DoG kernel · Integrative Project, Part I · UPS"* + nombre del autor).
- **Qué comando ejecutar:** Ninguno (lo genera `construir_video.py` desde `escenas.json`).
- **Qué decir exactamente en inglés:** *(Silencio de 4 segundos mientras aparece la portada.)*
- **Traducción al español:** *(Sin narración.)*
- **Pronunciación de términos técnicos difíciles:** Ninguno.
- **Evidencia de la rúbrica que demuestra:** Presentación formal del video-blog (Bloque Informe/Video, Criterio 4 — 20 %).

---

## S1 — Apertura y problema (0:04–0:48 · ~44 s · 95 palabras)

- **Qué mostrar:**
  1. `[EXISTENTE]` `resultados/etapa1_demo_eco.mp4` (17 s, rotulado *Pre-recorded clip · synthetic test scene*).
  2. `[EXISTENTE]` `resultados/etapa1_original_referencia_boceto_t100.png` (27 s: original | referencia | eco + boceto).
- **Qué comando ejecutar:** Ninguno para vídeo; grabar audio como `PRODUCCION_VIDEO/narracion/S1.wav`.
- **Qué decir exactamente en inglés:**
  > Hi! This is our integrative project for Computer Vision at Universidad Politécnica Salesiana. Our goal was to create our own real-time video effect: every frame becomes a pencil sketch, and the sketches of recent frames remain behind the moving subject as fading copies — a "sketch trail".
  >
  > The project had three engineering challenges. First, the effect is computationally expensive: several non-linear filters and a large convolution on every frame. Second, the same C++ algorithm had to run on a Linux desktop and on an Android phone. Third, we had to measure honestly when the GPU actually helps.
- **Traducción al español:**
  > ¡Hola! Este es nuestro proyecto integrador de Visión por Computador en la Universidad Politécnica Salesiana. Nuestro objetivo fue crear un efecto de vídeo propio en tiempo real: cada fotograma se convierte en un boceto a lápiz, y los bocetos de los fotogramas recientes quedan detrás del sujeto en movimiento como copias que se desvanecen: una «estela de bocetos».
  >
  > El proyecto tuvo tres retos de ingeniería. Primero, el efecto es computacionalmente costoso: varios filtros no lineales y una convolución grande en cada fotograma. Segundo, el mismo algoritmo en C++ tenía que ejecutarse en un escritorio Linux y en un teléfono Android. Tercero, teníamos que medir con honestidad cuándo ayuda realmente la GPU.
- **Pronunciación de términos técnicos difíciles:**
  - *integrative* → `IN-te-grei-tiv`
  - *sketch trail* → `skech treil`
  - *computationally* → `kom-piu-TEI-sho-na-li`
  - *non-linear* → `non-LI-ni-ar`
  - *convolution* → `kon-vo-LU-shon`
  - *algorithm* → `AL-go-ri-dm`
- **Evidencia de la rúbrica que demuestra:** Planteamiento del problema y visión global multiplataforma (Informe/Video Criterio 1 — 35 % y Criterio 4 — 20 %; Sistema Criterio 1 — 20 %).

---

## S2 — El efecto, paso a paso (0:48–1:32 · ~44 s · 97 palabras)

- **Qué mostrar:**
  1. `[EXISTENTE]` `resultados/etapa1_filtros_sin_con.png` (20 s: comparativa sin/con cada filtro).
  2. `[GRABAR → S2_depuracion.mkv, ~28 s]` Ventana 2D de depuración (mosaico 2×3) y ventana «Controles» sobre `vtest_x8.mp4`: encender `Depuracion = 1` y bajar a 0 y volver a subir, uno por uno (2–3 s cada cambio), `CLAHE`, `Mediana`, `Bilateral` y `Morfologia`.
- **Qué comando ejecutar:**
  ```bash
  ./build/vision.bin "$VIDEO" --2d
  ```
  *(Grabar solo las ventanas «Depuracion» y «Controles» en OBS como `PRODUCCION_VIDEO/grabaciones/S2_depuracion.mkv`. Audio: `S2.wav`.)*
- **Qué decir exactamente en inglés:**
  > Let me show you the pipeline step by step. First, we convert each frame to grayscale, and then we apply four classical filters we studied in class.
  >
  > CLAHE equalizes contrast locally, so the strokes stay stable under uneven lighting. The median filter removes impulse noise without shifting edges. The bilateral filter smooths flat textures while preserving strong edges, because it weights neighbors by both spatial distance and intensity similarity. Finally, after our own edge kernel, a morphological dilation thickens the pencil strokes.
  >
  > Each filter has a slider: moving it to zero turns it off, so we can verify its exact visual contribution live.
- **Traducción al español:**
  > Les muestro el pipeline paso a paso. Primero convertimos cada fotograma a escala de grises y luego aplicamos cuatro filtros clásicos que estudiamos en clase.
  >
  > CLAHE ecualiza el contraste localmente, para que los trazos se mantengan estables ante iluminación desigual. El filtro de mediana elimina el ruido impulsivo sin desplazar los bordes. El filtro bilateral suaviza texturas planas preservando los bordes fuertes, porque pondera a los vecinos tanto por distancia espacial como por similitud de intensidad. Finalmente, tras nuestro kernel propio de bordes, una dilatación morfológica engrosa los trazos de lápiz.
  >
  > Cada filtro tiene un deslizador: llevarlo a cero lo desactiva, así podemos verificar en vivo su aporte visual exacto.
- **Pronunciación de términos técnicos difíciles:**
  - *pipeline* → `PAIP-lain`
  - *grayscale* → `GREI-skeil`
  - *CLAHE* → `KLA-je` (o deletreado `si-el-ei-eich-i`)
  - *equalizes* → `I-kua-lai-ses`
  - *impulse noise* → `IM-pols nois`
  - *bilateral* → `bai-LA-te-ral`
  - *spatial* → `SPEI-shal`
  - *morphological dilation* → `mor-fo-LO-yi-kal dai-LEI-shon`
- **Evidencia de la rúbrica que demuestra:** ≥ 4 filtros clásicos de clase integrados con controles en vivo y evidencia visual de cada etapa (Sistema Criterio 2 — 25 %).

---

## S3 — Matemática del kernel DoG propio y de la estela (1:32–3:06 · ~94 s · 198 palabras)

- **Qué mostrar:**
  1. `[EXISTENTE]` `resultados/etapa1_kernel_dog_k11.png` (22 s: kernel DoG 11×11).
  2. `[EXISTENTE — tarjetas LaTeX automáticas]` 3 tarjetas generadas por `construir_video.py` (16 s c/u): ecuaciones del kernel DoG, extracción de trazo/papel y suma ponderada de la estela.
  3. `[EXISTENTE]` `resultados/etapa5/T45_trazo_peso_0.5_1.0_2.0.png` (24 s: efecto del peso $g = 0{,}5,\ 1{,}0,\ 2{,}0$).
- **Qué comando ejecutar:** Ninguno para vídeo (todas las piezas existen). Audio: `PRODUCCION_VIDEO/narracion/S3.wav`.
- **Qué decir exactamente en inglés:**
  > Our custom filter is a Difference of Gaussians, applied with OpenCV's `filter2D`. We subtract a wide Gaussian from a narrow Gaussian, each normalized to sum to one. The wide sigma equals k minus one divided by six, so three sigmas fit inside the k-by-k window. The narrow sigma is the wide sigma divided by 1.6, which approximates the Laplacian of Gaussian, following Marr and Hildreth.
  >
  > Two mathematical properties are essential. First, the kernel sums to zero, so any flat region produces exactly zero response and zero spurious strokes. Second, on the dark side of an edge the response is negative, and that is where we draw.
  >
  > Through explicit pixel manipulation, stroke darkness equals the minimum of 255 and fifty times the maximum of zero and minus g times E minus tau, where tau is the threshold and g is a live kernel weight. Because convolution is linear, scaling the kernel by g divides the effective threshold by g. With g equal to one, automated test T45 verifies bit-exact equivalence with our baseline sketch.
  >
  > Finally, the temporal trail is a weighted sum of N recent sketches spaced delta frames apart. Because all weights sum to one, a static background never darkens while moving edges leave fading trails.
- **Traducción al español:**
  > Nuestro filtro propio es una Diferencia de Gaussianas, aplicado con `filter2D` de OpenCV. Restamos una gaussiana ancha a una gaussiana estrecha, cada una normalizada para sumar uno. La sigma ancha equivale a k menos uno dividido entre seis, de modo que tres sigmas caben dentro de la ventana k por k. La sigma estrecha es la ancha dividida entre 1,6, lo que aproxima el Laplaciano de la Gaussiana, siguiendo a Marr y Hildreth.
  >
  > Dos propiedades matemáticas son esenciales. Primero, el kernel suma cero, por lo que cualquier región plana produce respuesta exactamente cero y cero trazos espurios. Segundo, en el lado oscuro de un borde la respuesta es negativa, y allí es donde dibujamos.
  >
  > Mediante manipulación explícita de píxeles, la oscuridad del trazo es el mínimo entre 255 y cincuenta veces el máximo entre cero y menos g por E menos tau, donde tau es el umbral y g es un peso en vivo del kernel. Como la convolución es lineal, escalar el kernel por g divide el umbral efectivo entre g. Con g igual a uno, la prueba automatizada T45 verifica equivalencia bit a bit con nuestro boceto base.
  >
  > Finalmente, la estela temporal es una suma ponderada de N bocetos recientes separados delta fotogramas. Como todos los pesos suman uno, un fondo estático nunca se oscurece mientras los bordes en movimiento dejan estelas que se desvanecen.
- **Pronunciación de términos técnicos difíciles:**
  - *Difference of Gaussians* → `DI-fe-rens ov GAU-sians`
  - *sigma* → `SIG-ma`
  - *Laplacian* → `la-PLA-sian`
  - *Marr and Hildreth* → `Mar and JIL-drez`
  - *spurious* → `SPIU-ri-os`
  - *tau* → `tau` (como en español)
  - *threshold* → `ZRESH-jould`
  - *weighted sum* → `WEI-ted sam`
- **Evidencia de la rúbrica que demuestra:** Diseño matemático justificado del filtro propio con `filter2D`, manipulación de píxeles y explicación matemática en el informe/video (Sistema Criterio 2 — 25 %; Informe/Video Criterio 2 — 25 %).

---

## S4 — Benchmark CPU frente a OpenCL T-API (3:06–4:36 · ~90 s · 205 palabras)

- **Qué mostrar:**
  1. `[GRABAR → S4_cpu_opencl.mkv, ~55 s]` Dos ventanas lado a lado: Terminal A con `nvidia-smi` y la app + Terminal B lanzadas con `prime-run`. Secuencia en vivo: (a) OpenCL = 1 mostrando ms bajos, (b) OpenCL = 0 mostrando subida de ms en CPU, (c) volver a OpenCL = 1, (d) subir `Kernel DoG` a 31 y `Bilateral` a 25 para saturar la CPU, (e) pulsar tecla `b` con la ventana enfocada para mostrar la comparación en Terminal B, (f) señalar `P0` y uso GPU en Terminal A.
  2. `[EXISTENTE]` `resultados/etapa2/grafica_fps_por_resolucion.png` (20 s).
  3. `[EXISTENTE]` `resultados/etapa2/grafica_carga_kernel_bilateral.png` (20 s).
- **Qué comando ejecutar:**
  - **Terminal A (monitor GPU sin nombres de proceso ni rutas):**
    ```bash
    nvidia-smi --query-gpu=pstate,utilization.gpu,clocks.sm,memory.used,pcie.link.gen.gpucurrent --format=csv -l 1
    ```
  - **Terminal B (app congelada con PRIME):**
    ```bash
    prime-run ./build/vision.bin "$VIDEO" --opencl
    ```
  *(Guardar captura de ambas ventanas en `PRODUCCION_VIDEO/grabaciones/S4_cpu_opencl.mkv`. Audio: `S4.wav`.)*
- **Qué decir exactamente en inglés:**
  > We wrote the effect only once as a C++ template. Compiled with `cv::Mat`, it runs on the CPU. Compiled with `cv::UMat`, OpenCV's Transparent API dispatches each operation as an OpenCL kernel on the GPU.
  >
  > One critical detail is synchronization: OpenCL calls are asynchronous, because a `UMat` call only enqueues work and returns immediately. Therefore, before stopping our timers we call `cv::ocl::finish`, and we measure upload, kernel execution, and download separately after warmup.
  >
  > On an NVIDIA RTX 3060 Laptop GPU, at 640 by 480, our fastest CPU baseline needs 9.56 milliseconds per frame, while OpenCL takes 1.43 milliseconds including transfers — a 6.7 times total speed-up. At 1280 by 720, OpenCL reaches 8.6 times faster. Under maximum load, with kernel size 31 and bilateral diameter 25 at 640 by 480, the CPU slows to 26.48 milliseconds while OpenCL stays at 1.89 milliseconds: 14 times faster.
  >
  > Notice we compare against the fastest CPU configuration, disabling Intel IPP, because IPP runs the bilateral filter single-threaded here and would artificially inflate our speed-up.
  >
  > Finally, `nvidia-smi` confirms real GPU execution: an average 53.4 percent GPU utilization and 146 megabytes of process VRAM in OpenCL mode, versus zero megabytes of VRAM in CPU mode.
- **Traducción al español:**
  > Escribimos el efecto una sola vez como una plantilla de C++. Compilada con `cv::Mat`, corre en la CPU. Compilada con `cv::UMat`, la API transparente de OpenCV despacha cada operación como un kernel OpenCL en la GPU.
  >
  > Un detalle crítico es la sincronización: las llamadas OpenCL son asíncronas, porque una llamada con `UMat` solo encola trabajo y retorna enseguida. Por ello, antes de detener el cronómetro llamamos a `cv::ocl::finish`, y medimos por separado la subida, la ejecución del núcleo y la bajada tras calentamiento.
  >
  > En una NVIDIA RTX 3060 de portátil, a 640 por 480, nuestra CPU de referencia más rápida necesita 9,56 milisegundos por fotograma, mientras OpenCL tarda 1,43 milisegundos con transferencias incluidas: un speedup total de 6,7 veces. A 1280 por 720, OpenCL es 8,6 veces más rápido. Bajo carga máxima, con kernel 31 y diámetro bilateral 25 a 640 por 480, la CPU baja a 26,48 milisegundos mientras OpenCL se queda en 1,89 milisegundos: 14 veces más rápido.
  >
  > Nótese que comparamos contra la configuración más rápida de CPU, desactivando Intel IPP, porque aquí IPP ejecuta el filtro bilateral en un solo hilo e inflaría artificialmente nuestro speedup.
  >
  > Por último, `nvidia-smi` confirma la ejecución real en GPU: un promedio de 53,4 % de uso de GPU y 146 megabytes de VRAM del proceso en modo OpenCL, frente a cero megabytes de VRAM en modo CPU.
- **Pronunciación de términos técnicos difíciles:**
  - *template* → `TEM-pleit`
  - *Transparent API* → `trans-PA-rent ei-pi-ai`
  - *dispatches* → `dis-PA-ches`
  - *asynchronous* → `ei-SIN-kro-nos`
  - *enqueues* → `en-KIUS`
  - *baseline* → `BEIS-lain`
  - *single-threaded* → `SIN-gol ZRE-ded`
  - *VRAM* → `vi-ram`
- **Evidencia de la rúbrica que demuestra:** Benchmark OpenCL T-API (`UMat` vs `Mat`), saturación en vivo, latencia en pantalla y evidencia de GPU/VRAM superior a CPU/RAM (Sistema Criterio 3 — 25 %; Informe/Video Criterio 2 — 25 %).

---

## S5 — Integración Espacial 3D con VTK (4:36–5:48 · ~72 s · 155 palabras)

- **Qué mostrar:**
  1. `[EXISTENTE]` `resultados/etapa3/vista3d_prisma_pantalla.mp4` (30 s: prisma en pantalla real con Intel iGPU).
  2. `[GRABAR → S5_prisma_prime.mkv, ~45 s]` Solo la ventana 3D lanzada con `prime-run`: rotar el prisma suavemente con el botón izquierdo del ratón, acercar/alejar con la rueda y pulsar `r` para recentrar.
- **Qué comando ejecutar:**
  ```bash
  prime-run ./build/vision.bin "$VIDEO" --opencl --objeto prisma --giro 30
  ```
  *(Guardar captura de la ventana 3D en `PRODUCCION_VIDEO/grabaciones/S5_prisma_prime.mkv`. Audio: `S5.wav`.)*
- **Qué decir exactamente en inglés:**
  > On the desktop, the video is never limited to a flat `imshow` window. Using OpenCV's `viz` module built on VTK, every processed frame becomes a live dynamic texture on a 3D plane or on a rotating six-face prism.
  >
  > Each face has its own rotation and translation pose, and the virtual camera follows the pinhole model: the focal length equals half the image height divided by the tangent of fifteen degrees, and pixel u maps to u plus 0.5 over the image width.
  >
  > We verified this geometry mathematically in test T37: projecting the 3D corners with our camera matrix and comparing them against the real VTK render gave a reprojection error below 2.5 pixels.
  >
  > We also discovered an important hardware effect on hybrid laptops: by default, the Intel integrated GPU draws VTK while the NVIDIA card drops to a low-power state, limiting real screen speed to 25.5 FPS. Launching with PRIME keeps the RTX 3060 rendering and computing in P0, raising real display speed to 71.9 FPS.
- **Traducción al español:**
  > En el escritorio, el vídeo nunca queda limitado a una ventana plana `imshow`. Usando el módulo `viz` de OpenCV construido sobre VTK, cada fotograma procesado se convierte en una textura dinámica en vivo sobre un plano 3D o sobre un prisma rotatorio de seis caras.
  >
  > Cada cara tiene su propia pose de rotación y traslación, y la cámara virtual sigue el modelo pinhole: la distancia focal equivale a la mitad de la altura de imagen dividida entre la tangente de quince grados, y el píxel u se mapea a u más 0,5 sobre el ancho de imagen.
  >
  > Verificamos esta geometría matemáticamente en la prueba T37: proyectar las esquinas 3D con nuestra matriz de cámara y compararlas contra el render real de VTK dio un error de reproyección menor a 2,5 píxeles.
  >
  > También descubrimos un efecto de hardware importante en portátiles híbridos: por defecto, la GPU integrada Intel dibuja VTK mientras la tarjeta NVIDIA cae a un estado de bajo consumo, limitando la velocidad real en pantalla a 25,5 FPS. Lanzar con PRIME mantiene a la RTX 3060 dibujando y calculando en P0, elevando la velocidad real en pantalla a 71,9 FPS.
- **Pronunciación de términos técnicos difíciles:**
  - *dynamic texture* → `dai-NA-mik TEKS-chur`
  - *rotating prism* → `rou-TEI-ting PRI-sm`
  - *pinhole* → `PIN-joul`
  - *focal length* → `FOU-kal lengz`
  - *tangent* → `TAN-yent`
  - *reprojection* → `ri-pro-YEK-shon`
  - *hybrid* → `JAI-brid`
  - *offload / PRIME* → `OF-loud` / `praim`
- **Evidencia de la rúbrica que demuestra:** Integración espacial 3D con `cv::viz` / VTK (30 % del bloque Sistema, sin penalización de reducción al 15 %), proyección pinhole verificada y rendimiento real de despliegue.

---

## S6 — Aplicación Android nativa: Eco Boceto 1.3 (5:48–6:45 · ~57 s · 139 palabras)

- **Qué mostrar:**
  1. `[EXISTENTE]` `resultados/app_eco_boceto/movimiento/camara_virtual_emulador_estelas.mp4` (28 s, rótulo fijo: *ANDROID EMULATOR · Eco Boceto app · virtual camera · NO OpenCL*).
  2. `[EXISTENTE]` `resultados/app_eco_boceto/movimiento/secuencia_sintetica_estelas.mp4` (11 s, rótulo fijo: *SYNTHETIC TEST SEQUENCE · processed by native code · not a camera*).
  3. `[EXISTENTE]` `resultados/app_eco_boceto/emulador/03_panel_avanzado_vertical.png` (18 s, rótulo fijo: *ANDROID EMULATOR · advanced panel · NO OpenCL*).
  *(Opcional solo si decides grabar el Galaxy A56 sin rostros ni datos personales; si no, usa exactamente estos 3 archivos ya existentes.)*
- **Qué comando ejecutar:** Ninguno para vídeo. Audio: `PRODUCCION_VIDEO/narracion/S6.wav`.
- **Qué decir exactamente en inglés:**
  > We also built a native Android application called Eco Boceto 1.3. It opens directly into the live effect: one switch compares the original camera feed against the sketch trails, a slider adjusts the number of trail layers, and a dedicated button swaps between the rear and front cameras with automatic horizontal mirroring on the front camera and an eight-second recovery watchdog.
  >
  > Every frame passes through JNI into the exact same C++ `EcoBoceto` core used on desktop; we did not rewrite the algorithm in Java. An advanced panel exposes all filter parameters, intermediate stages, and an on-device benchmark.
  >
  > On a physical Samsung Galaxy A56, OpenCV 4.14 found no usable OpenCL runtime, so the app ran purely on the CPU: in our sustained 13.4-minute session on version 1.2 it achieved 29.7 FPS and 21.0 milliseconds native time, and on version 1.3 it reached 29.4 FPS with the rear camera and 23.8 FPS with the front camera. For privacy, the footage shown here comes from the Android emulator and a synthetic test sequence.
- **Traducción al español:**
  > También construimos una aplicación Android nativa llamada Eco Boceto 1.3. Abre directamente en el efecto en vivo: un selector compara la cámara original contra las estelas de bocetos, un deslizador ajusta el número de capas de estela y un botón dedicado alterna entre las cámaras trasera y frontal, con espejo horizontal automático en la frontal y una vigilancia de recuperación de ocho segundos.
  >
  > Cada fotograma pasa por JNI exactamente al mismo núcleo C++ `EcoBoceto` usado en escritorio; no reescribimos el algoritmo en Java. Un panel avanzado expone todos los parámetros de los filtros, las etapas intermedias y un benchmark en el dispositivo.
  >
  > En un Samsung Galaxy A56 físico, OpenCV 4.14 no encontró un runtime OpenCL utilizable, así que la app corrió únicamente en CPU: en nuestra sesión sostenida de 13,4 minutos en la versión 1.2 alcanzó 29,7 FPS y 21,0 milisegundos nativos, y en la versión 1.3 obtuvo 29,4 FPS con la cámara trasera y 23,8 FPS con la frontal. Por privacidad, las imágenes mostradas aquí provienen del emulador Android y de una secuencia sintética de prueba.
- **Pronunciación de términos técnicos difíciles:**
  - *rear and front cameras* → `riar and front KA-me-ras`
  - *horizontal mirroring* → `jo-ri-ZON-tal MI-ro-ring`
  - *watchdog* → `WOCH-dog`
  - *JNI* → `yei-en-ai`
  - *intermediate stages* → `in-ter-MI-di-et STEI-yes`
  - *runtime* → `RAN-taim`
  - *sustained* → `sos-TEIND`
  - *synthetic* → `sin-ZE-tik`
  - *emulator* → `E-miu-lei-tor`
- **Evidencia de la rúbrica que demuestra:** Arquitectura multiplataforma con C++ nativo en Android vía JNI, vistas original/efecto/pasos intermedios y honestidad metodológica sobre OpenCL móvil (Sistema Criterio 1 — 20 % y Criterio 4 — 30 %).

---

## S7 — Resultados, limitaciones, pruebas y declaración de IA (6:45–7:53 · ~68 s · 146 palabras)

- **Qué mostrar:**
  1. `[EXISTENTE]` `resultados/etapa2/grafica_memoria_por_modo.png` (22 s: RAM pico y VRAM del proceso).
  2. `[EXISTENTE]` `resultados/etapa3/grafica_latencia_con_y_sin_vtk.png` (22 s: latencia completa con y sin VTK).
  3. `[EXISTENTE — tarjeta automática]` Tarjeta de limitaciones generada por `construir_video.py` (24 s).
- **Qué comando ejecutar:** Ninguno para vídeo. Audio: `PRODUCCION_VIDEO/narracion/S7.wav`.
- **Qué decir exactamente en inglés:**
  > To summarize, Eco Boceto combines a custom zero-sum DoG kernel, four classical filters, and a weighted temporal trail inside one C++ template that runs on CPU, desktop OpenCL, VTK 3D, and Android JNI.
  >
  > On desktop, OpenCL achieved 6.7 to 14.0 times total speed-up over the fastest CPU baseline, transfers included. We also learned that transfers, GPU power states, and the choice of CPU baseline can shift speed-ups dramatically, so proper synchronization and honest baselines are essential.
  >
  > Every metric presented is backed by saved logs and automated tests on disk: 45 passing desktop tests with OpenCV 4.14 and 31 passing instrumented tests on the Android 16 emulator. Our main limitation is that OpenCV found no usable OpenCL runtime on our Samsung Galaxy A56, leaving mobile GPU speed-up unmeasured.
  >
  > Finally, we used AI coding assistance — Claude Code during development and Antigravity for final documentation review *[confirmar/ajustar herramientas antes de grabar]*. We declare this transparently in our report, verified all code with tests, and take full responsibility for explaining every single line. Thank you for watching!
- **Traducción al español:**
  > En resumen, Eco Boceto combina un kernel DoG propio de suma cero, cuatro filtros clásicos y una estela temporal ponderada dentro de una única plantilla C++ que se ejecuta en CPU, OpenCL de escritorio, VTK 3D y Android JNI.
  >
  > En escritorio, OpenCL alcanzó entre 6,7 y 14,0 veces de aceleración total sobre la CPU más rápida de referencia, transferencias incluidas. También aprendimos que las transferencias, los estados de energía de la GPU y la elección de la CPU base pueden cambiar el speedup drásticamente, por lo que una sincronización correcta y referencias honestas son esenciales.
  >
  > Cada métrica presentada está respaldada por registros guardados y pruebas automatizadas en disco: 45 pruebas de escritorio aprobadas con OpenCV 4.14 y 31 pruebas instrumentadas aprobadas en el emulador Android 16. Nuestra principal limitación es que OpenCV no encontró un runtime OpenCL utilizable en nuestro Samsung Galaxy A56, dejando sin medir la aceleración GPU en móvil.
  >
  > Por último, utilizamos asistencia de programación con IA — Claude Code durante el desarrollo y Antigravity para la revisión documental final *[confirmar/ajustar antes de grabar]*. Lo declaramos con transparencia en el informe, verificamos todo el código con pruebas y asumimos plena responsabilidad de explicar cada línea. ¡Gracias por vernos!
- **Pronunciación de términos técnicos difíciles:**
  - *summarize* → `SA-ma-rais`
  - *zero-sum* → `ZI-rou sam`
  - *dramatically* → `dra-MA-ti-ka-li`
  - *synchronization* → `sin-kro-nai-ZEI-shon`
  - *instrumented* → `IN-stru-men-ted`
  - *unmeasured* → `an-ME-shurd`
  - *transparently* → `trans-PA-rent-li`
  - *responsibility* → `ri-spon-sa-BI-li-ti`
- **Evidencia de la rúbrica que demuestra:** Gráficas de memoria/latencia, conclusiones honestas sobre limitaciones, respaldo cuantitativo reproducible y transparencia ética/académica (Informe/Video Criterios 2, 3 y 4; prepara la pregunta H4 del Factor de Sustentación).

---

## FIN — Tarjeta de cierre (7:53–7:59 · 6 s)

- **Qué mostrar:** tarjeta final generada por `construir_video.py` (Web 2.0, `vtest.avi`, rótulos de emulador, versiones OpenCV 4.14 / VTK 9.7.1 / NDK 30).
- **Qué comando ejecutar:** Ninguno.
- **Qué decir exactamente en inglés:** *(Silencio de 6 s.)*
- **Traducción al español:** *(Sin narración.)*
- **Pronunciación de términos técnicos difíciles:** Ninguno.
- **Evidencia de la rúbrica que demuestra:** Atribución limpia de entradas y versiones técnicas (Informe/Video Criterio 4 — 20 %).
