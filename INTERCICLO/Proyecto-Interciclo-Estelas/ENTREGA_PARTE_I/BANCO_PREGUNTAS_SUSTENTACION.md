# Banco de preguntas de sustentación (Parte I)

> Índice: [README.md](README.md) · Demostración: [GUIA_DEMOSTRACION.md](GUIA_DEMOSTRACION.md) · Informe: [INFORME_PARTE_I.md](INFORME_PARTE_I.md)

La nota del sistema se multiplica por un factor de sustentación de 0,0 a 1,0. Este banco reúne preguntas probables del profesor y responde cada una con el código real.

**Cómo estudiarlo:**
1. Leer la pregunta y responderla en voz alta, sin mirar.
2. Abrir el enlace al código y seguir las líneas.
3. Cuando haya una prueba citada, ejecutarla (`cd build && ./pruebas.bin ./vision.bin T21`) y relacionar su resultado con la respuesta.

No hay que memorizar frases: si una respuesta no se entiende con el código delante, hay que preguntar antes de la defensa. Las líneas citadas están validadas contra la versión **Eco Boceto 1.3 congelada** (rama `feat/eco-boceto-camera-switch`).

---

## A. Kernel DoG propio y `filter2D`

**A1. ¿Cuál es su filtro propio y por qué eligieron una diferencia de gaussianas?**
- Es un kernel DoG: una gaussiana estrecha menos una ancha, cada una normalizada para sumar 1.
- Es un filtro pasa banda: quita el nivel medio (zonas planas) y el ruido muy fino, y responde a los bordes de una escala.
- Con razón σ₂/σ₁ = 1,6 aproxima al laplaciano de la gaussiana (Marr y Hildreth, 1980), cuyos cruces por cero marcan los bordes.
- Para un boceto conviene porque da un trazo en un solo lado del borde, el oscuro, como el sombreado de un lápiz.

Código: [EcoBoceto.cpp:80–94](codigo/EcoBoceto.cpp#L80-L94) (`kernelDoG`); la razón 1,6 está en [EcoBoceto.cpp:16](codigo/EcoBoceto.cpp#L16).

**A2. ¿Cómo eligieron σ₁ y σ₂?**
- $\sigma_2 = (k-1)/6$: el radio de 3σ₂ es (k−1)/2, que es justo el radio de la ventana k×k. La gaussiana ancha cabe completa (99,7 % de su masa) y no se trunca.
- $\sigma_1 = \sigma_2/1{,}6$, por la aproximación al LoG.

Así un solo parámetro, k, fija la escala del borde.

Código: [EcoBoceto.cpp:83](codigo/EcoBoceto.cpp#L83).

**A3. ¿Por qué la suma del kernel es cero y qué consecuencia tiene?**
- Cada gaussiana se divide por su suma (línea 91), así que $\sum h = 1 - 1 = 0$.
- En una zona de intensidad constante, $E = h * I = I \sum h = 0$: no hay trazo donde no hay borde, como en una derivada.
- T21 comprueba que la suma es menor que $10^{-5}$.

Código: [EcoBoceto.cpp:91](codigo/EcoBoceto.cpp#L91).

**A4. ¿Por qué el trazo aparece en el lado oscuro del borde?**
- En el lado oscuro, la gaussiana estrecha promedia valores oscuros y la ancha alcanza a promediar parte del lado claro: estrecha − ancha < 0.
- Por eso E < 0 ahí, y se dibuja donde −E supera el umbral τ.
- T21, con un borde 60 | 180 y k = 11: −8,61 en el lado oscuro y +8,61 en el claro.

**A5. ¿Qué hace exactamente `filter2D` y por qué la salida es `CV_32F`?**
- `filter2D` calcula la correlación del kernel con la imagen. Como el DoG es simétrico, es igual a la convolución.
- La salida va en coma flotante porque la respuesta tiene signo y decimales: en 8 bits se perderían los valores negativos, que son justamente los trazos.
- En la CPU, para kernels grandes (k² ≥ 50), OpenCV hace la correlación con la DFT: mismo resultado, otro algoritmo (`FUNDAMENTO_TECNICO.md`).

Código: [EcoBoceto.cpp:130](codigo/EcoBoceto.cpp#L130).

**A6. ¿Cómo se convierte la respuesta en un trazo?**
- Fórmula: $D = \min(255,\ 50\cdot\max(0, -E-\tau))$, hecha en tres operaciones de píxel:
  1. `convertTo` con escala −1 y desplazamiento −τ da −E−τ;
  2. `threshold` con `THRESH_TOZERO` deja en 0 lo negativo;
  3. `convertTo` a 8 bits con escala 50 satura a 255.
- Con τ = 1, una respuesta de −6,1 ya es negro.

Código: [EcoBoceto.cpp:135–137](codigo/EcoBoceto.cpp#L135-L137); ganancia en [EcoBoceto.cpp:18](codigo/EcoBoceto.cpp#L18).

**A7. ¿Qué es el «peso del kernel» que agregaron y cómo cambia el resultado?**
- Es un factor g que multiplica los coeficientes: $h' = g\,h$. La barrita vale g × 10, de 1 a 50.
- La convolución es lineal, así que $E' = gE$. En el trazo, $\max(0, -gE-\tau) = g\,\max(0, -E-\tau/g)$:
  - el umbral efectivo baja a τ/g;
  - la pendiente sube a 50g;
  - la forma del kernel y su suma cero no cambian.
- Con g = 1 (valor 10) el resultado es idéntico al anterior.
- T45: diferencia 0 con g = 1; respuesta exactamente doble con g = 2; píxeles de trazo 14 285 / 16 431 / 18 585 con g = 0,5 / 1 / 2.

Código: [EcoBoceto.hpp:36](codigo/EcoBoceto.hpp#L36), [EcoBoceto.cpp:91](codigo/EcoBoceto.cpp#L91) y [EcoBoceto.cpp:130](codigo/EcoBoceto.cpp#L130); barrita en [Principal.cpp:137](codigo/Principal.cpp#L137).

**A8. ¿Por qué el tamaño k sirve para «saturar» el procesamiento?**
- En OpenCL, `filter2D` es una convolución directa: k² multiplicaciones y sumas por píxel. Con k = 31 son 961 por píxel; a 640×480, unos 295 millones por fotograma (el núcleo OpenCL pasa de 0,97 a 1,48 ms de k = 11 a 31).
- En la CPU, OpenCV 4.14 cambia a la DFT cuando el kernel tiene 50 coeficientes o más (k ≥ 9; `filter.dispatch.cpp:1244` de OpenCV), y el tiempo casi no crece: 9,56 → 10,79 ms. Por eso en la CPU satura más el diámetro del bilateral (d = 25: 25,19 ms).
- Los dos juntos son el control de carga que pide la guía.
- Benchmark a 640×480: la CPU sin IPP pasa de 9,56 a 26,48 ms (k = 31, d = 25), mientras que OpenCL pasa de 1,43 a 1,89 ms.

Código: [Principal.cpp:136](codigo/Principal.cpp#L136).

## B. Los cuatro filtros

**B1. ¿Qué hace CLAHE y por qué está primero?**
- Ecualiza el histograma por bloques de 8×8 y recorta cada histograma en un límite (valor de la barrita / 10) antes de ecualizar, para no amplificar el ruido.
- Va primero porque iguala el contraste local: sin él, en una zona oscura el borde daría una respuesta pequeña y no se dibujaría.
- Es el Ejemplo 5 de clase.

Código: [EcoBoceto.cpp:107](codigo/EcoBoceto.cpp#L107).

**B2. ¿Para qué sirve la mediana y qué limitación tiene con OpenCL?**
- Reemplaza cada píxel por la mediana de su ventana. Un punto de ruido impulsivo no cambia la mediana, así que desaparece, sin difuminar los bordes como un promedio.
- Sin ella, el DoG convertiría cada punto en un trazo.
- OpenCV 4.14 solo tiene la mediana en OpenCL para ventanas de 3 o 5. Con 7 o más, la T-API la ejecuta en la CPU; la app lo avisa en pantalla y el speedup cae a 1,3×.

Código: [EcoBoceto.cpp:114](codigo/EcoBoceto.cpp#L114); aviso en [Principal.cpp:600](codigo/Principal.cpp#L600).

**B3. ¿Cómo funciona el bilateral y por qué no un gaussiano?**
- Pondera a cada vecino por dos gaussianas: la distancia espacial (σ_s = d/3) y la diferencia de intensidad (σ_c = 30).
- Las texturas suaves (diferencias menores que ~30) se promedian; los contornos fuertes no, porque el vecino del otro lado pesa casi 0.
- Un gaussiano borraría también los bordes que queremos dibujar.
- T22: el trazo de una textura baja de 3360 a 0 píxeles y el de un borde fuerte se conserva.

Código: [EcoBoceto.cpp:122](codigo/EcoBoceto.cpp#L122); σ_c en [EcoBoceto.cpp:17](codigo/EcoBoceto.cpp#L17).

**B4. ¿Qué hace la morfología en su pipeline?**
- Una dilatación con un elemento elíptico s×s sobre la imagen de trazos: cada píxel toma el máximo de su vecindad, así el trazo se ensancha (grosor del lápiz).
- T22: el área de una línea crece 293 / 493 / 705 / 917 píxeles con s = 1 / 3 / 5 / 7.
- Es el Ejemplo 7 de clase.

Código: [EcoBoceto.cpp:142](codigo/EcoBoceto.cpp#L142).

**B5. ¿Por qué ese orden: CLAHE, mediana, bilateral y DoG?**
1. Primero se normaliza el contraste.
2. Se quitan los impulsos antes del bilateral, porque el bilateral los conservaría al verlos como «bordes».
3. Se suavizan las texturas para que el DoG no las dibuje.
4. Al final se detectan los bordes.

Cada filtro se puede apagar con su valor mínimo para mostrar su efecto.

**B6. ¿Cómo se compone el boceto final?**
- **Papel:** $P = 255 - D$ (`bitwise_not`).
- **Base:** $B = c\,I + 255(1-c)$, con c = % de color.
- **Boceto:** $S = B \odot P / 255$ (`multiply`).

Multiplicar oscurece como el grafito: P = 0 da negro y P = 255 deja la base.

Código: [EcoBoceto.cpp:149–153](codigo/EcoBoceto.cpp#L149-L153).

## C. Búfer temporal (eco)

**C1. ¿Cuál es la ecuación del eco y cómo se calculan los pesos?**
- $O(t) = \sum_k w_k S(t-k\Delta)$, con $w_0 = \alpha$ y $w_k = (1-\alpha)/(N-1)$.
- Al principio, cuando todavía faltan capas, los pesos se renormalizan para sumar 1 y el fondo no se oscurece.
- La suma se hace en flotante con `addWeighted` y se redondea una sola vez al final.

Código: [EcoBoceto.cpp:53](codigo/EcoBoceto.cpp#L53) (`pesos`) y [EcoBoceto.cpp:183–193](codigo/EcoBoceto.cpp#L183-L193).

**C2. ¿Cuántos fotogramas guardan y cómo?**
- $(N-1)\Delta + 1$ capas: con N = 9 y Δ = 10, 81.
- Es un `deque`: se agrega al final y se quita del principio (T18 y T41 comprueban el límite).
- Se guarda un `clone()` para que el búfer no comparta memoria con el fotograma siguiente.
- A 640×480 en BGR, 81 capas ocupan unos 75 MB; con OpenCL viven en la VRAM.

Código: [EcoBoceto.cpp:45](codigo/EcoBoceto.cpp#L45) y [EcoBoceto.cpp:177](codigo/EcoBoceto.cpp#L177); búfer en [EcoBoceto.hpp:55](codigo/EcoBoceto.hpp#L55).

**C3. ¿Por qué primero el boceto y después el eco, y no al revés?**
- Si se hiciera el eco del video y luego el boceto, el borde de una copia translúcida tendría contraste $w_k C$ y su respuesta DoG sería $w_k E$, que el umbral τ borraría.
- Con el eco de bocetos, cada copia conserva su trazo completo, con opacidad $w_k$.
- T23: oscuridad en la zona de los ecos de 30,6 frente a 12,1.

**C4. ¿Qué pasa si cambia el tamaño del video o el pipeline?**
- El búfer se vacía: no se pueden sumar imágenes de distinto tamaño, ni mezclar capas de CPU y GPU.
- Pasa al girar el teléfono y al cambiar la barrita OpenCL.

Código: [EcoBoceto.cpp:174](codigo/EcoBoceto.cpp#L174) y [Principal.cpp:464–467](codigo/Principal.cpp#L464-L467).

## D. `Mat`, `UMat` y OpenCL

**D1. ¿Cuál es la diferencia entre `cv::Mat` y `cv::UMat`?**
- **`Mat`** vive en la RAM y sus funciones se ejecutan en la CPU y terminan antes de volver.
- **`UMat`** vive en un búfer OpenCL (en la RTX, en la VRAM): sus funciones **encolan** un kernel y vuelven enseguida, y si no hay versión OpenCL o no hay dispositivo, la T-API ejecuta la versión de CPU.
- **Una sola implementación:** el efecto es una plantilla compilada dos veces.

Código: [EcoBoceto.hpp:51](codigo/EcoBoceto.hpp#L51), [EcoBoceto.hpp:71–72](codigo/EcoBoceto.hpp#L71-L72) y [EcoBoceto.cpp:215–216](codigo/EcoBoceto.cpp#L215-L216).

**D2. ¿Por qué llaman a `cv::ocl::finish()` antes de medir?**
- Las llamadas con `UMat` son asíncronas. Sin `finish()` se mediría el tiempo de encolar, no el de procesar.
- Se espera a la GPU al cerrar cada parte: subida, núcleo y bajada.

Código: [Rendimiento.cpp:87](codigo/Rendimiento.cpp#L87) y [Rendimiento.cpp:94](codigo/Rendimiento.cpp#L94) (benchmark); [Principal.cpp:491–494](codigo/Principal.cpp#L491-L494) (en vivo).

**D3. ¿Qué miden la subida, el núcleo y la bajada?**
- **Subida:** `copyTo` de RAM a VRAM.
- **Núcleo:** `procesar` más `finish`.
- **Bajada:** VRAM a RAM, para mostrar o exportar.
- Las transferencias van por PCIe 4.0 ×4 y suman el 31–36 % del total. Por eso el speedup total es menor que el del núcleo.

Código: [Principal.cpp:490](codigo/Principal.cpp#L490); medición en [Rendimiento.cpp:79](codigo/Rendimiento.cpp#L79) (`procesarUno`).

**D4. ¿Cómo saben que de verdad corre en la GPU y no en la CPU?**

Seis evidencias (Etapa 2):
1. `describirOpenCL()` informa la RTX 3060, y `clinfo` muestra una sola plataforma.
2. `nvidia-smi` lista 146 MB del proceso solo en modo OpenCL.
3. El uso de la GPU es de 53 % durante la medición OpenCL, contra 0 % en CPU.
4. La caché de OpenCV tiene los kernels compilados.
5. El perfil por etapa cambia: el bilateral tarda 0,28 ms en GPU contra 4,38 ms en CPU.
6. La salida difiere un poco de la CPU, pero es idéntica cuando OpenCL está apagado (T29).

Código: [Rendimiento.cpp:258](codigo/Rendimiento.cpp#L258) y [Rendimiento.cpp:216](codigo/Rendimiento.cpp#L216).

**D5. ¿Por qué la salida OpenCL no es idéntica a la de la CPU?**
- CLAHE y el bilateral en OpenCL redondean distinto en algunos píxeles (±1 o 2 niveles). El DoG y la rampa del trazo amplifican esas diferencias cerca del umbral τ.
- La diferencia media es mínima: MAE ≤ 0,1 y PSNR ≥ 50 dB (T26). La máxima puede llegar a algunas decenas de niveles en píxeles aislados.

Código: [Rendimiento.cpp:167](codigo/Rendimiento.cpp#L167) (`compararPipelines`) y [Rendimiento.cpp:195](codigo/Rendimiento.cpp#L195) (PSNR).

**D6. ¿Por qué comparan contra la «CPU más rápida» y no contra la CPU por defecto?**
- El bilateral de IPP decide sus hilos con una fórmula interna (`ippiSuggestThreadsNum`) y aquí usa uno solo hasta 1280×720. Con IPP, la CPU es más lenta que sin él: 22,17 contra 9,56 ms.
- Comparar contra la más lenta inflaría el speedup hasta 86×. Por eso se mide la CPU con y sin IPP y se usa la más rápida.

Código: [Rendimiento.cpp:395](codigo/Rendimiento.cpp#L395).

**D7. ¿Por qué a ritmo de cámara (30 FPS) OpenCL casi no gana?**
- Entre fotograma y fotograma la GPU queda ociosa, y el driver la baja a P8 (210 MHz) y PCIe gen1. Cada fotograma la encuentra «dormida»: 8,83 ms con OpenCL contra 8,98 en CPU.
- Con carga continua la GPU se mantiene en P0 y vuelve la ventaja.
- Por eso el benchmark hace un calentamiento de al menos 1 s y registra el estado de la GPU.

Código: [Rendimiento.cpp:110–113](codigo/Rendimiento.cpp#L110-L113).

**D8. ¿Por qué el primer fotograma con OpenCL tarda más?**
- Los kernels OpenCL se compilan la primera vez (JIT del driver): 874–924 ms en frío, sin cachés.
- `filter2D` lleva los coeficientes del kernel como constantes del programa, así que cada tamaño nuevo de k es un programa nuevo.
- Por eso el primer fotograma se informa aparte y no entra en la mediana.

**D9. ¿Qué funciones de su pipeline no tienen versión OpenCL?**
- En OpenCV 4.14, la mediana con ventana mayor que 5.
- `filter2D` puede caer a la CPU en algunos dispositivos si su grupo de trabajo no cubre el kernel. No pasa en la RTX. En el Galaxy A56 no se pudo ver, porque OpenCV no encontró OpenCL; en un teléfono con OpenCL lo revelaría el perfil por etapa.
- OpenCV no informa en tiempo de ejecución qué llamada cayó a la CPU. Se detecta con el aviso de la mediana y con el perfil por etapa.

**D10. ¿Qué es la ley de Amdahl en su caso?**
- Las transferencias no se aceleran. A 720p suman 1,07 ms.
- Aunque el núcleo fuera instantáneo, el speedup total contra la CPU sin IPP no podría pasar de 25,73 / 1,07 ≈ 24×. El medido es 8,6×.

## E. Memoria, CPU y latencia

**E1. ¿Cómo miden la RAM y la VRAM del proceso?**
- **RAM:** `VmRSS` (actual) y `VmHWM` (pico) de `/proc/self/status`.
- **VRAM:** `nvidia-smi pmon`, que también ve los contextos gráficos de VTK.
- **En Android** no hay medida de la GPU por proceso sin root.

Código: [Rendimiento.cpp:245](codigo/Rendimiento.cpp#L245) (RAM) y [Rendimiento.cpp:216–235](codigo/Rendimiento.cpp#L216-L235) (VRAM).

**E2. ¿Por qué el modo OpenCL usa más RAM que el de CPU?**
- Son 168 MB más de RAM pico. El benchmark mide que solo activar OpenCL (runtime, contexto y cola) sube la RAM de 127,3 a 321,5 MB antes de procesar un fotograma: el aumento viene de inicializar OpenCL, no de las imágenes. No se midió cómo se reparte dentro del driver. La VRAM del proceso es 146 MB, de los cuales 112 MB aparecen al crear el contexto.
- CPU: 104 MB de RAM y 0 de VRAM. OpenCL: 272 MB de RAM y 146 de VRAM.

**E3. ¿Cómo miden el uso de CPU, y qué significa un 120 %?**
- **Escritorio:** tiempo de CPU del proceso (`clock()`, todos los hilos) dividido por el tiempo real y por los 8 hilos lógicos: es un % **del total**.
- **Android:** `Process.getElapsedCpuTime()` sobre el tiempo real de cada ventana de 1 s. Se muestra como % **de un núcleo** (120 % = 1,2 núcleos ocupados en promedio) y como % del total (120 / 4 = 30 % en el emulador de 4 vCPU). En el Galaxy A56, de 8 núcleos, la mediana fue de 264 % de un núcleo (registro de 13,4 min de la 1.2).
- En un SoC big.LITTLE los núcleos no son iguales, así que el % del total es aproximado.

Código: [Principal.cpp:550](codigo/Principal.cpp#L550); [MainActivity.java:365–366](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L365-L366) y [MainActivity.java:426–429](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L426-L429) (`porcentajeCPU`).

**E4. ¿Qué diferencia hay entre los FPS de proceso y los FPS reales?**
- **FPS de proceso:** 1000 / ms del pipeline, lo que podría procesar la GPU (261 FPS con OpenCL sin ventanas).
- **FPS reales:** 1000 / ms del bucle completo (captura, proceso, escena, presentación y eventos), lo que ve el usuario (72 FPS con VTK y PRIME).
- **En Android:** «extremo a extremo» va de la entrega de la cámara al dibujo, sin contar el sensor ni la composición de la pantalla. Lo mide `VistaCamara`.

Código: [VistaCamara.java:21–24](codigo/android/app/src/main/java/ups/giiata/estelas/VistaCamara.java#L21-L24).

## F. VTK y modelo pinhole

**F1. ¿Cómo muestran el video en 3D?**
- **Plano:** un `viz::WImage3D`, con `setImage` en cada fotograma.
- **Prisma:** un `viz::WMesh` de 24 vértices con coordenadas de textura y 12 triángulos, sin iluminación, para ver los colores exactos.
- **Interacción:** el ratón gira y acerca la cámara.

Código: [Vista3D.cpp:184](codigo/Vista3D.cpp#L184), [Vista3D.cpp:49](codigo/Vista3D.cpp#L49) (`mallaPrisma`) y [Vista3D.cpp:181](codigo/Vista3D.cpp#L181).

**F2. ¿Qué transformaciones afines usan?**
- Cada cara tiene una pose $[R \mid t]$ (`Affine3d`): las columnas de R son los ejes de la cara y t es su centro.
- El objeto gira con $R_y(\theta)$, con θ += ω·Δt, para que no dependa de los FPS.
- La cadena de coordenadas es: local de la cara → objeto → mundo → cámara.

Código: [Vista3D.cpp:26](codigo/Vista3D.cpp#L26) (`carasPrisma`), [Vista3D.cpp:69](codigo/Vista3D.cpp#L69) (`poseObjeto`) y [Vista3D.cpp:76](codigo/Vista3D.cpp#L76) (`poseCamara`).

**F3. ¿Cómo es el modelo pinhole de la vista y cómo lo comprobaron?**
- **Fórmula:** $s\,[u,v,1]^T = K\,[R \mid t]\,[X,Y,Z,1]^T$, con $f = (H/2)/\tan 15°$, porque el ángulo de visión vertical de VTK es de 30°. Para 1280×720, f = 1343,5 px.
- **Comprobación (T37):** se proyectan las esquinas con la K que informa VTK y se comparan con el render real: 1,81 / 2,45 / 1,94 px de error.

Código: [Vista3D.cpp:89](codigo/Vista3D.cpp#L89) (`proyectar`) y [Vista3D.cpp:256](codigo/Vista3D.cpp#L256) (`intrinsecos`).

**F4. ¿Cómo se mapea un píxel a la textura?**
- $s = (u + 0{,}5)/W$ y $t = (v + 0{,}5)/H$, el centro del píxel.
- Los vértices de cada cara llevan (0,0), (1,0), (1,1) y (0,1).
- La GPU interpola (s/Z, t/Z, 1/Z) con corrección de perspectiva.
- T33 encuentra los colores exactos de 4 cuadrantes en el render.

Código: [Vista3D.cpp:41](codigo/Vista3D.cpp#L41) (`coordTextura`).

**F5. ¿Por qué se recortaba el objeto al girar y cómo lo resolvieron?**
- VTK solo dibuja entre dos planos de recorte que calcula con los objetos visibles. Un plano de grosor 0 deja un rango mínimo y, al girar, sus bordes quedaban fuera.
- Se agregó un cubo invisible que encierra lo que barre el objeto al girar.
- La cámara se coloca después de agregar el objeto.

Código: [Vista3D.cpp:193](codigo/Vista3D.cpp#L193) y [Vista3D.cpp:199–200](codigo/Vista3D.cpp#L199-L200).

**F6. ¿Por qué hace falta PRIME?**
- En este portátil Optimus, OpenGL (VTK) usa por defecto la Intel integrada, y la NVIDIA solo recibe ráfagas de trabajo OpenCL: baja a P5 o P8 y el pipeline pasa de 2,1 a 13 ms.
- Con `__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`, la NVIDIA procesa y dibuja, y la vista pasa de 25 a 72 FPS reales.

## G. Android y JNI

**G1. ¿Cómo está organizada la app?**
1. La interfaz Java recibe el fotograma de la cámara.
2. `Procesador.procesar` (`native`) pasa al puente `native-lib.cpp`.
3. `ProcesadorAndroid` recibe el fotograma y llama a `EcoBocetoT<Mat|UMat>`, **el mismo archivo** del escritorio.

El núcleo se compila desde la carpeta del proyecto, sin copias.

Código: [Procesador.java:37](codigo/android/app/src/main/java/ups/giiata/estelas/Procesador.java#L37), [native-lib.cpp:78](codigo/android/app/src/main/cpp/native-lib.cpp#L78), [ProcesadorAndroid.cpp:125](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L125) y [CMakeLists.txt:14–16](codigo/android/app/src/main/cpp/CMakeLists.txt#L14-L16).

**G2. ¿Cómo pasan la imagen de Java a C++?**
- Como en el tutorial: `Mat.getNativeObjAddr()` da la dirección del `cv::Mat` nativo, y C++ la convierte con `reinterpret_cast` sin copiar la imagen.
- Los parámetros llegan en un `int[]` de 17 valores.
- La cámara entrega RGBA, el núcleo trabaja en BGR y la vista vuelve a RGBA.

Código: [native-lib.cpp:54](codigo/android/app/src/main/cpp/native-lib.cpp#L54), [native-lib.cpp:86](codigo/android/app/src/main/cpp/native-lib.cpp#L86), y [ProcesadorAndroid.cpp:128](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L128) y [:181](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L181).

**G3. ¿En qué hilo se procesa? ¿Se bloquea la interfaz?**
- En el hilo de la cámara (`onCameraFrame`), nunca en el principal.
- La interfaz solo publica un arreglo nuevo de parámetros (`volatile int[]` clonado en `fijar`) cuando el usuario mueve un control.
- Los métodos de `Procesador` son `synchronized`, así que liberar el objeto nunca coincide con un fotograma en curso.

Código: [MainActivity.java:313–349](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L313-L349), [MainActivity.java:612–616](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L612-L616) y [Procesador.java:51](codigo/android/app/src/main/java/ups/giiata/estelas/Procesador.java#L51).

**G4. ¿Cómo saben si el teléfono tiene OpenCL? ¿No lo suponen?**
- No se supone. Al iniciar, `describirOpenCL()` consulta `haveOpenCL()`, `useOpenCL()` y el dispositivo, y lo escribe en logcat.
- En cada fotograma se llama a `setUseOpenCL` **en el hilo de la cámara**, porque el indicador es de cada hilo.
- La etiqueta «OpenCL (UMat)» solo aparece si `useOpenCL()` fue verdadero.
- El manifiesto declara `libOpenCL.so` como opcional: desde Android 12 una app solo puede cargar las librerías del fabricante que declara.
- **En el Galaxy A56:** el fabricante publica `libOpenCL.so` y la app la declara, pero OpenCV 4.14 informa `haveOpenCL()=0`: no encontró un runtime utilizable. La app usa la CPU y lo indica.

Código: [native-lib.cpp:98–101](codigo/android/app/src/main/cpp/native-lib.cpp#L98-L101), [ProcesadorAndroid.cpp:141](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L141), [ProcesadorAndroid.cpp:156](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L156) y [AndroidManifest.xml:16–17](codigo/android/app/src/main/AndroidManifest.xml#L16-L17).

**G5. ¿Qué pasa en un teléfono sin OpenCL?**
- El interruptor queda deshabilitado y la pantalla lo explica.
- Si se pide OpenCL igual, la T-API ejecuta la versión de CPU y la etiqueta dice «UMat sin OpenCL (CPU)».
- La prueba instrumentada en el emulador, que no tiene OpenCL, da una salida idéntica a la CPU (diferencia 0).
- Es el caso real del Galaxy A56: corrió en la CPU con 29,7 FPS en pantalla y 21,0 ms nativos (medianas de 13,4 min, app 1.2). En el móvil no hay comparación CPU/OpenCL; la de la GPU es la del escritorio.

**G6. ¿Qué pasa si C++ lanza una excepción?**
- `protegido` la atrapa y la convierte en una excepción de Java (`ThrowNew`).
- La app la muestra y deja ver el fotograma original, en lugar de cerrarse.

Código: [native-lib.cpp:25–39](codigo/android/app/src/main/cpp/native-lib.cpp#L25-L39).

**G7. ¿Por qué enlazan `opencv_java` y no `find_package(OpenCV)` como el tutorial?**
- Con el SDK de Android, `find_package(OpenCV)` sin componentes enlaza los módulos estáticos. Además `OpenCVLoader` carga `libopencv_java4.so`: habría dos copias de OpenCV, cada una con su estado OpenCL.
- Con el componente `opencv_java` hay una sola copia, como en los ejemplos oficiales del SDK.

Código: [CMakeLists.txt:11](codigo/android/app/src/main/cpp/CMakeLists.txt#L11).

**G8. ¿Cómo manejan la pausa, el giro y el cierre?**
- **Pausa y reanudación:** pausar detiene la cámara, `disableView` espera al fotograma en curso y cancela la vigilancia; reanudar la vuelve a abrir.
- **Giro:** con `configChanges` la actividad no se recrea, la cámara se reinicia girada, el panel se reacomoda en `onConfigurationChanged` y el núcleo vacía el eco por el cambio de tamaño.
- **Recreación:** si Android recrea la actividad, los parámetros y la cámara elegida se guardan en `onSaveInstanceState` (`saveEnabled="false"` evita que los widgets pisen los parámetros).
- **Cierre:** libera la memoria nativa.

Código: [AndroidManifest.xml:23](codigo/android/app/src/main/AndroidManifest.xml#L23), [MainActivity.java:230–274](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L230-L274); prueba `CicloDeVidaTest`.

**G9. ¿Por qué hay un APK por ABI?**
- El teléfono es ARM64 y el emulador x86_64. El APK solo arm64 pesa 27,7 MB, contra 90 MB del universal.
- Se excluyen armeabi-v7a y x86 del SDK de OpenCV porque para ellas no se compila la librería propia.

Código: [build.gradle.kts:30–42](codigo/android/app/build.gradle.kts#L30-L42).

**G10. (Eco Boceto 1.3) ¿Cómo cambia entre la cámara trasera y la frontal sin mezclar estelas?**
- Solo muestra el botón si `CameraManager` detecta trasera y frontal (`LENS_FACING_BACK` y `LENS_FACING_FRONT`).
- `cambiarCamara()` detiene la vista (`disableView`), crea un `Procesador` nativo nuevo (historial vacío) y cierra el anterior, conserva `parametros` en Java, cambia `CAMERA_ID_FRONT`/`CAMERA_ID_BACK` y reabre la cámara.
- En cámara frontal se aplica `Core.flip(rgba, rgba, 1)` una sola vez antes de procesar (para que el texto de «Etapas» no salga invertido).

Código: [MainActivity.java:316–318](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L316-L318), [MainActivity.java:509–557](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L509-L557); prueba `CambioDeCamaraTest`.

**G11. (Eco Boceto 1.3) ¿Cómo funciona la recuperación automática si una cámara no envía imágenes?**
- `vigilarCamara()` corre cada 0,5 s dentro del latido de EN DIRECTO.
- Si hay permiso concedido, la cámara fue pedida y pasan 8 s (`ESPERA_CAMARA_NS`) sin ningún fotograma (`ultimaLlegada`), prueba una única vez la otra cámara; si tampoco responde, fija `camaraDesde = 0` y muestra `avisoCamara` (sin bucles infinitos).
- Se cancela en `onPause` y nunca confunde falta de permiso con fallo de cámara.

Código: [MainActivity.java:106–133](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L106-L133) y [MainActivity.java:562–579](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L562-L579).

**G12. (Eco Boceto 1.3) ¿Cómo evitan que se corte el ícono de ajustes y cómo manejan Atrás en Android 16/17?**
- El chip `rendimiento` vive en un `FrameLayout` con `layout_weight="1"` y `ellipsize="end"` (`maxLines="1"`), de modo que los botones de ayuda y ajustes conservan siempre sus 44 dp.
- Para el botón Atrás en Android 13+, `capa()` registra `OnBackInvokedCallback` solo mientras el panel o el informe están visibles, y lo desregistra al cerrarlos (en Android ≤ 12 usa `onBackPressed`).

Código: [activity_main.xml:58–98](codigo/android/app/src/main/res/layout/activity_main.xml#L58-L98) y [MainActivity.java:749–782](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L749-L782).

## H. Decisiones, pruebas y uso de IA

**H1. ¿Por qué su efecto es distinto al de otros grupos?**
- No es el *Sketch* básico de la guía: combina el boceto con un kernel DoG propio (con su tamaño y peso) y un eco temporal ponderado de los bocetos, inspirado en el efecto de copias translúcidas de un video de Fernanfloo.

**H2. ¿Cómo saben que todo funciona?**
- 45 pruebas de escritorio con OpenCV 4.14 y 5.0.
- ASan + UBSan.
- Pruebas instrumentadas en Android, en el emulador: 11/11 hasta la Etapa 6, 17/17 y 22/22 en la 1.2, 27/27 en la 1.3 inicial y 31/31 en la 1.3 final, con cámara trasera y frontal.
- Dos corridas del benchmark: la mayor diferencia fue de 4,7 % en OpenCL.
- Mediciones en la pantalla real.
- La app en un teléfono físico (Galaxy A56): registros por segundo y benchmark de la propia app. El espejo de la frontal, las estelas y la orientación los verificó el estudiante a simple vista, sin grabación.

Las pruebas usan fotogramas sintéticos con resultados esperados conocidos.

**H3. ¿Qué limitaciones tiene?**
- Un solo modelo de teléfono (Galaxy A56) y sin OpenCL en el móvil: no hay comparación CPU/OpenCL en un teléfono.
- El portátil no tiene cámara hoy.
- La latencia de Android no incluye el sensor ni la pantalla.
- En Android no se puede medir la memoria de la GPU por proceso.

**H4. ¿Usaron IA? ¿Qué parte escribió usted?**
- Sí: Claude Code, como se declara en el informe (sección 14 y anexo C) y en `DECLARACION_USO_IA.md`.
- **[RESPUESTA PERSONAL DEL ESTUDIANTE: qué decidió, qué revisó, qué ejecutó y qué cambió.]**
- Lo importante para la defensa: explicar cualquier línea de este banco sin leerla.
