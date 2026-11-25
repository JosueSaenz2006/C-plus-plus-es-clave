# Simulacro de sustentación: preguntas técnicas de mayor riesgo

> Banco completo: [BANCO_PREGUNTAS_SUSTENTACION.md](BANCO_PREGUNTAS_SUSTENTACION.md) · Revisión: [REVISION_FINAL_PARTE_I.md](REVISION_FINAL_PARTE_I.md)

**Cómo usarlo.**
- Responde en voz alta, sin leer, en 2 minutos por pregunta. Después compara con la respuesta.
- Se eligieron las 11 preguntas que más pesan en el factor individual: kernels, estelas, OpenCL, VTK, JNI y uso de IA.
- Cada respuesta cita el fragmento de código que la respalda (archivo:línea del código actual) y la explicación matemática.
- Este material lo redactó la herramienta de IA a partir del código. Practicarlo es tarea del estudiante.

---

## 1. ¿Cómo está construido tu kernel DoG y por qué no dibuja nada en una pared lisa?

`EcoBoceto.cpp:83` y `:91`:
```cpp
double sigma2 = (k - 1) / 6.0, sigma1 = sigma2 / RAZON_DOG;      // RAZON_DOG = 1.6
Mat h = (g1 / sum(g1)[0] - g2 / sum(g2)[0]) * peso;
```
- **Fórmula:** $h = g\,(G_{\sigma_1}/\sum G_{\sigma_1} - G_{\sigma_2}/\sum G_{\sigma_2})$.
- **Sigmas:** $3\sigma_2$ es el radio de la ventana, y la razón 1,6 hace que la DoG aproxime al LoG (Marr–Hildreth). Con k = 11, $\sigma_2 = 1{,}67$ y $\sigma_1 = 1{,}04$.
- **Suma cero:** cada gaussiana suma 1, así que $\sum h = g(1 - 1) = 0$. En una zona de nivel constante c: $E = \sum h(u)\,c = c\sum h = 0$ (T21 lo mide: $|\sum h| < 10^{-6}$).
- **Trampa probable:** «`filter2D` es correlación, no convolución». Es cierto, pero h es simétrico, $h(x,y) = h(-x,-y)$, así que dan lo mismo.

## 2. ¿Qué hace el peso g y qué demuestra T45?

`EcoBoceto.cpp:130` y `:135-137`:
```cpp
filter2D(suavizada, respuesta, CV_32F, kernelDoG(kernelPropio, pesoDoG / 10.0));
respuesta.convertTo(negativa, CV_32F, -1.0, -umbralTrazo);       // -gE - tau
threshold(negativa, negativa, 0, 0, THRESH_TOZERO);              // max(0, .)
negativa.convertTo(trazos, CV_8U, GANANCIA_TRAZO);               // x50 y satura a 255
```
- **Linealidad:** el kernel aplicado es $h = g\,h_1$ ($h_1$, el kernel con g = 1), así que $h * I = g\,(h_1 * I) = g E$, con $E = h_1 * I$.
- **Rampa del trazo:** $D = \min(255,\ 50\max(0, -gE - \tau))$.
  - el trazo empieza cuando $-E > \tau/g$;
  - la pendiente es $50g$;
  - satura (negro) cuando $-E \ge (5{,}1 + \tau)/g$.
- **T45:** con g = 1 la salida es idéntica a la versión anterior; con g = 2 la respuesta es exactamente el doble. Los píxeles de trazo crecen 14 285 → 16 431 → 18 585 para g = 0,5, 1 y 2.

## 3. ¿Cómo calculas la estela y por qué el fondo no se oscurece?

`EcoBoceto.cpp:183-193`:
```cpp
int disponibles = std::min(capas, ((int)buffer.size() - 1) / separacion + 1);
vector<double> w = pesos(disponibles);
buffer.back().convertTo(acumulado, CV_32FC3, w[0]);
addWeighted(acumulado, 1.0, capa, w[k], 0.0, acumulado, CV_32F);  // por cada eco k
acumulado.convertTo(salida, CV_8UC3);                             // un solo redondeo
```
- **Suma ponderada:** $O(t) = \sum_{k=0}^{N-1} w_k S(t - k\Delta)$, con $w_0 = \alpha$ y $w_k = (1-\alpha)/(N-1)$.
- **Fondo estable:** como $\sum w_k = 1$, un fondo inmóvil B da $O = B\sum w_k = B$.
- **Búfer:** basta con $(N-1)\Delta + 1 \le 81$ capas.
- **Arranque:** mientras faltan capas, los pesos se renormalizan.
- **¿Por qué en flotante?** Hay un solo redondeo final (error ≤ 0,5 niveles) en lugar de uno por capa.
- **Ruido:** queda $\sigma\sqrt{\sum w_k^2}$; con 5 pesos iguales, $0{,}45\,\sigma$.

## 4. Si subes k a 31, ¿por qué la CPU casi no se entera y la GPU sí?

- OpenCV 4.14 elige el algoritmo de `filter2D` según el tamaño del kernel (`modules/imgproc/src/filter.dispatch.cpp:1244-1245` de OpenCV).
- **En la CPU:** para una entrada de 8 bits con salida `CV_32F`, si $k^2 \ge 50$ (k ≥ 9) usa la DFT. Su costo crece poco con k: la CPU sin IPP pasa de 9,56 a 10,79 ms de k = 11 a 31 (640×480).
- **En OpenCL:** la convolución es directa, $k^2$ operaciones por píxel (961 con k = 31). El núcleo pasa de 0,97 a 1,48 ms.
- **Qué satura la CPU:** el diámetro del bilateral (d = 25: 25,19 ms). Los dos controles juntos son la «saturación en vivo» que pide la guía.

## 5. ¿Cómo pruebas que OpenCL corre en la GPU y no en la CPU?

Seis evidencias independientes (informe, sección 9.4):
1. el dispositivo que informa OpenCV es la RTX 3060;
2. `nvidia-smi` muestra 53,4 % de uso medio en los tramos OpenCL, frente a 0,3 % y 0,0 % en los de CPU;
3. el proceso tiene 146 MB de VRAM solo en modo OpenCL;
4. la caché de kernels compilados tiene un programa por cada función;
5. el perfil por etapa: bilateral 0,28 frente a 4,38 ms a 720p;
6. sin dispositivo, la ruta `UMat` da diferencia 0 con la CPU (T29); con la GPU aparece un MAE de alrededor de 0,01 (otra aritmética).

**Trampa probable:** «`useOpenCL()` devuelve true, entonces usa la GPU». No basta: solo dice que la T-API está activada.

## 6. ¿Para qué llamas a `ocl::finish()` y qué medirías sin él?

`Rendimiento.cpp:86-94`:
```cpp
fotograma.copyTo(entrada); // RAM -> VRAM
ocl::finish();
resultado = eco.procesar(entrada);
ocl::finish();             // espera a que terminen los kernels que encoló procesar()
```
- **Sin `finish()`:** las funciones sobre `UMat` solo encolan kernels, y el reloj mediría microsegundos de encolado.
- **Medición:** $T = T_{subida} + T_{núcleo} + T_{bajada}$ y $S = T_{CPU,\ mejor} / T$.
- **Calentamiento:** max(30 fotogramas, capacidad del búfer, 1 s), porque el primer fotograma compila kernels (4,7–49 ms).
- **Cota tipo Amdahl a 720p:** aunque el núcleo fuera instantáneo, $S \le 25{,}73 / (0{,}58 + 0{,}49) \approx 24\times$.

## 7. ¿Por qué a ritmo de cámara OpenCL no gana, y por qué PRIME triplica los FPS?

- **A 30 FPS:** entre fotogramas la GPU queda ociosa 30 ms y el driver la baja a P8 (210 MHz, PCIe gen1). Resultado: 8,83 ms en OpenCL frente a 8,98 ms en la mejor CPU. Con fotogramas seguidos se queda en P0 (≈2 GHz, PCIe gen4).
- **Con la Intel dibujando VTK** (Optimus por defecto): la NVIDIA solo recibe ráfagas y el pipeline sube a 13,26 ms (25,5 FPS de presentación).
- **Con PRIME** dibuja la NVIDIA, que se mantiene en P0: 2,54 ms y 71,9 FPS de presentación.
- **Distinción:** son FPS de presentación (bucle completo), no de procesamiento.

## 8. Explica la proyección pinhole y cómo verificaste que VTK coincide

`Vista3D.cpp:89-92`:
```cpp
Point2d proyectar(const Matx33d &K, const Affine3d &camara, Vec3d puntoMundo){
    Vec3d c = camara.inv() * puntoMundo; // mundo -> cámara: R^T (P - C)
    return Point2d(K(0, 0) * c[0] / c[2] + K(0, 2), K(1, 1) * c[1] / c[2] + K(1, 2));
}
```
- **Focal:** VTK usa un ángulo de visión vertical de 30°, así que $f = (H/2)/\tan 15^\circ$ = 1343,5 px a 720 px de alto.
- **Proyección:** $u = f X_c/Z_c + c_x$ y $v = f Y_c/Z_c + c_y$.
- **Textura:** el píxel (u, v) va a $s = (u + \tfrac12)/W$ y $t = (v + \tfrac12)/H$.
- **Verificación:** T33 y T37 buscan en el render real las esquinas proyectadas. El error es de 1,81 px de frente, 2,45 px con giro de 35° y 1,94 px con la cámara oblicua.

## 9. ¿Qué cruza exactamente la frontera JNI y cuánto cuesta?

`native-lib.cpp:78-96`:
```cpp
JNIEXPORT jdoubleArray JNICALL Java_ups_giiata_estelas_Procesador_procesar(JNIEnv *env, jclass, jlong h, jlong rgba,
                                                                          jlong salida, jintArray parametros){
    ...
    env->GetIntArrayRegion(parametros, 0, N_PARAMETROS, v.data());
    p.procesar(mat(rgba), mat(salida));
```
- **Qué cruza:** las direcciones nativas de las `cv::Mat` (`jlong`, sin copiar píxeles), un `int[17]` de parámetros y la vuelta de un `double[7]` con los tiempos.
- **Errores:** las excepciones de C++ vuelven a Java como excepciones (`protegido`), sin cerrar la app.
- **Costo:** la mediana JNI menos la nativa da menos de 0,1 ms (28,04 frente a 28,00 ms en el emulador).

## 10. ¿Cómo decide la app Android si usa OpenCL? ¿Qué pasa en el emulador y en el teléfono?

`ProcesadorAndroid.cpp:141` y `:156`:
```cpp
ocl::setUseOpenCL(openCL); // el indicador es de cada hilo, y la cámara entrega los fotogramas en su propio hilo
tiempos.openCL = ocl::useOpenCL();       // false: no hay dispositivo y la T-API ejecutó todo en la CPU
```
- **Detección:** se consultan `haveOpenCL()` y el dispositivo, y el interruptor solo se habilita si existe.
- **Manifiesto:** declara `libOpenCL.so` como librería nativa opcional (Android 12 o superior).
- **En el emulador:** `haveOpenCL()=0`, el interruptor queda apagado y la salida por la CPU es idéntica (diferencia 0).
- **En el teléfono** (Samsung Galaxy A56, 24 de noviembre de 2026): el fabricante publica `libOpenCL.so` y la app la declara, pero OpenCV 4.14 informa `haveOpenCL()=0`, porque no encontró un runtime OpenCL utilizable. La app corre en la CPU y lo indica: 29,7 FPS en pantalla y 21,0 ms nativos (medianas de 13,4 min).
- **Respuesta honesta:** «en el móvil no pude comparar CPU y OpenCL; la comparación con la GPU es la del escritorio».
- **Trampa probable:** «si el teléfono trae `libOpenCL.so`, ¿por qué no usa la GPU?». Que la librería exista y esté declarada no basta: OpenCV tiene que encontrar un runtime utilizable, y en el A56 no lo encontró. Por eso la app no afirma aceleración por GPU.

## 11. ¿Qué parte del trabajo hiciste tú y qué hizo la IA?

**[COMPLETAR por el estudiante, con sus propias palabras.]** Debe coincidir con la sección 14 del informe:
- la herramienta de IA escribió la mayor parte del código, las pruebas y los documentos;
- el estudiante definió la idea del eco, impuso las restricciones de honestidad, revisó y aprobó cada etapa y eligió las herramientas;
- añade qué revisaste línea por línea y qué ejecutaste en persona.

---

## 12. Preguntas adicionales por nivel de dificultad (Eco Boceto 1.3 congelada)

### Nivel Básico (fundamentos y funcionamiento general)
- **B1.** ¿Qué hace cada uno de los 4 filtros clásicos del boceto y qué pasa si los apagas en vivo? → *CLAHE iguala contraste local; mediana quita ruido impulsivo; bilateral suaviza texturas respetando contornos; dilatación engrosa el trazo.* (`EcoBoceto.cpp:106-143`)
- **B2.** ¿Qué espacios de color usa el proyecto y por qué no usa HSV? → *BGR (escritorio), RGBA (cámara Android) y gris (filtrado). No usa HSV porque no segmenta por color de prenda.* (`EcoBoceto.cpp:100`, `ProcesadorAndroid.cpp:128,181`)
- **B3.** ¿Por qué la cámara frontal se invierte con `Core.flip(rgba, rgba, 1)` y dónde ocurre? → *OpenCV rota la frontal pero no la espeja; se invierte una sola vez antes del procesador para que las etiquetas de «Etapas» se lean derechas.* (`MainActivity.java:316-318`)

### Nivel Intermedio (arquitectura, memoria y control en tiempo real)
- **I1.** ¿Cómo garantiza Eco Boceto 1.3 que cambiar de cámara no mezcle estelas de la trasera y la frontal? → *Detiene Camera2 (`disableView`), crea un `Procesador` nativo nuevo (búfer vacío), libera el anterior y conserva `parametros` en Java.* (`MainActivity.java:531-547`)
- **I2.** ¿Por qué el watchdog espera 8 segundos y solo intenta una vez la otra cámara? → *En el Galaxy A56 un cambio normal tarda ~4 s (8 s evita falsos positivos); tras un intento muestra aviso fijo sin entrar en bucles, y se cancela en `onPause`.* (`MainActivity.java:106,562-579`)
- **I3.** ¿Por qué `activity_main.xml` pone `saveEnabled="false"` en `SeekBar` y `RadioButton`? → *Para que la restauración automática de vistas de Android después de `onCreate` no dispare listeners que pisen los parámetros restaurados de `onSaveInstanceState`.* (`activity_main.xml:2-3`)

### Nivel Avanzado (C++17, OpenCL, VTK y JNI)
- **A1.** ¿Por qué `Vista3D` define `~Vista3D() = default` en el `.cpp` y usa un cubo invisible de opacidad `0.0`? → *PIMPL con `unique_ptr<Impl>` exige tipo completo al destruir; el cubo fija la caja envolvente de `resetCamera()` para que los planos *near/far* no corten el plano al girar.* (`Vista3D.hpp:58-60`, `Vista3D.cpp:142,188-202`)
- **A2.** ¿Cómo evita `Principal.cpp` que consultar `nvidia-smi` (~50 ms) desplome los FPS? → *Lanza `consultarGPU` con `std::async` cada 1 s y comprueba `wait_for(0)` sin bloquear el bucle.* (`Principal.cpp:554-560`, `Rendimiento.cpp:221-241`)
- **A3.** ¿Qué evita `protegido<R, F>` en `native-lib.cpp` y cómo se libera la copia de fotogramas del benchmark? → *Impide que excepciones C++ crucen JNI y maten el proceso; el puntero `jlong` de `copiarRecientes` se toma en un `unique_ptr<vector<Mat>>` al entrar a `benchmark()`.* (`native-lib.cpp:24-41,118-146`)

---

## 13. Ejercicios matemáticos manuales de examen oral

1. **Almacenamiento del búfer temporal (`Unidad-1.pdf`, §1.4):**
   *Enunciado:* Calcula la memoria del búfer máximo de Eco Boceto ($N=9, \Delta=10$) a $640\times 480$ en BGR de 8 bits.
   *Resolución:* $B = (9-1)\cdot 10 + 1 = 81$ fotogramas; $1\text{ fotograma} = 640 \times 480 \times 3 = 921\,600\text{ B}$; total $= 81 \times 921\,600 = 74\,649\,600\text{ B} \approx 71{,}2\text{ MiB}$.
2. **Proyección Pinhole (`Vista3D.cpp:89-92`):**
   *Enunciado:* Ventana $1280\times 720$, $\text{FOV}_y = 30^\circ$, punto en coordenadas de cámara $P_c = (1{,}0,\ -0{,}5,\ 5{,}0)$. Halla $f$ y $(u, v)$.
   *Resolución:* $f = 360 / \tan 15^\circ \approx 1343{,}5\text{ px}$; $u = 1343{,}5(1{,}0/5{,}0) + 640 = 908{,}7\text{ px}$; $v = 1343{,}5(-0{,}5/5{,}0) + 360 = 225{,}7\text{ px}$.
3. **Rampa del trazo con peso $g$ (`EcoBoceto.cpp:130-137`):**
   *Enunciado:* Si la respuesta base ($g=1$) es $E = -2{,}0$ y $\tau = 1$, calcula la oscuridad $D$ y el papel $P$ para $g = 1$ y $g = 2$.
   *Resolución:* $D = \min(255, 50\max(0, -gE-\tau))$. Para $g=1$: $D = 50(2-1) = 50 \Rightarrow P = 205$. Para $g=2$: $D = 50(4-1) = 150 \Rightarrow P = 105$. (Satura a negro en $-E \ge (5{,}1+\tau)/g$: $-6{,}1$ con $g=1$; $-3{,}05$ con $g=2$.)
4. **Cota de Amdahl por transferencias PCIe (`Rendimiento.cpp`):**
   *Enunciado:* A 720p, la mejor CPU tarda $25{,}73\text{ ms}$ y las transferencias OpenCL (subida + bajada) suman $1{,}07\text{ ms}$. ¿Cuál es el speedup máximo teórico aunque el núcleo GPU tardara $0\text{ ms}$?
   *Resolución:* $S_{\max} = 25{,}73 / 1{,}07 \approx 24{,}0\times$ (el medido real es $8{,}6\times$).

---

## 14. Interpretación rigurosa de resultados CPU vs. GPU

- **Por qué medimos CPU con IPP y sin IPP:** el bilateral de IPP usa 1 hilo hasta 720p ($392{,}8\text{ ms}$ en carga máxima frente a $62{,}5\text{ ms}$ sin IPP). Usar CPU por defecto inflaría el speedup a $86\times$; reportamos el speedup honesto contra la CPU más rápida ($6{,}7\times$ a $14{,}0\times$).
- **Por qué a 30 FPS OpenCL da $1{,}0\times$ ($8{,}83$ vs. $8{,}98\text{ ms}$):** entre fotogramas la GPU queda ociosa ~30 ms y el driver baja a P8 ($210\text{ MHz}$, PCIe gen1). Con carga sostenida o PRIME permanece en P0.
- **Por qué el Galaxy A56 solo corre en CPU aunque exista `libOpenCL.so`:** el archivo está publicado y declarado en `AndroidManifest.xml`, pero OpenCV 4.14 devuelve `haveOpenCL()=0` (sin runtime OpenCL utilizable). No afirmamos aceleración GPU móvil.
- **Por qué no se comparan directamente las sesiones 1.2, 1.3 inicial y 1.3 final en el A56:** cambian la orientación (`480×640` vertical vs. `640×480` horizontal), la iluminación y la escena (por ejemplo, $29{,}4$ frente a $24{,}1\text{ FPS}$ en trasera).

---

## 15. Preguntas capciosas sobre autoría y comprensión (Factor Individual 0,0–1,0)

1. *«Si la IA escribió la mayor parte del código, ¿por qué merece factor 1,0?»*
   **Clave:** citar la política de la guía (se permite usar LLMs si se cita con transparencia y se comprende toda la lógica), explicar tu dirección del diseño (eco tipo Fernanfloo, restricciones de honestidad, pruebas físicas) y demostrarlo explicando cualquier bloque en vivo sin leer.
2. *«¿Qué función del código NO salió de los ejemplos de clase y cómo funciona?»*
   **Clave:** señalar explícitamente el kernel DoG propio (`EcoBoceto.cpp:80-94`), el eco temporal en `deque` (`EcoBoceto.cpp:173-195`), la plantilla `EcoBocetoT<M>`, el volumen invisible VTK (`Vista3D.cpp:188-195`) o el watchdog de 8 s (`MainActivity.java:562-579`), y explicar uno con su fórmula o diagrama.
3. *«Si cambio `pesoDoG` de 10 a 30, ¿la suma del kernel deja de ser cero?»*
   **Clave:** **no**; multiplicar $h_1$ por $g=3$ da $\sum (3h_1) = 3\sum h_1 = 0$. Una pared lisa sigue dando respuesta 0; solo cambia el umbral efectivo ($\tau/3$) y la pendiente ($150$).
4. *«¿Puedes asegurar que tu app Android aceleró con OpenCL en el teléfono?»*
   **Clave:** **no, y lo declaramos explícitamente**; en el Galaxy A56 `haveOpenCL()=0`, así que la app corrió en CPU ($29{,}7\text{ FPS}$ en 1.2) y la comparación con GPU demostrada es la del escritorio (RTX 3060) más la prueba T42 sobre `ProcesadorAndroid`.

---

**Criterio para darse por preparado:** responder las 11 preguntas nucleares y los 4 ejercicios manuales sin leer, señalar el archivo de cada respuesta en la 1.3 congelada, defender los 6 bloques de `docs/entrega/CODIGO_AVANZADO_EXPLICADO.md` y nombrar con honestidad las limitaciones reales (un solo teléfono sin OpenCL móvil, sin webcam en el portátil).
