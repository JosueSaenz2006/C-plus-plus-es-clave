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

## 10. ¿Cómo decide la app Android si usa OpenCL? ¿Qué pasa en el emulador?

`ProcesadorAndroid.cpp:141` y `:156`:
```cpp
ocl::setUseOpenCL(openCL); // el indicador es de cada hilo, y la cámara entrega los fotogramas en su propio hilo
tiempos.openCL = ocl::useOpenCL();       // false: no hay dispositivo y la T-API ejecutó todo en la CPU
```
- **Detección:** se consultan `haveOpenCL()` y el dispositivo, y el interruptor solo se habilita si existe.
- **Manifiesto:** declara `libOpenCL.so` como librería nativa opcional (Android 12 o superior).
- **En el emulador:** `haveOpenCL()=0`, el interruptor queda apagado y la salida por la CPU es idéntica (diferencia 0).
- **En un teléfono:** no está probado. La respuesta honesta es «el APK arm64 está compilado; no tengo mediciones en un teléfono».

## 11. ¿Qué parte del trabajo hiciste tú y qué hizo la IA?

**[COMPLETAR por el estudiante, con sus propias palabras.]** Debe coincidir con la sección 14 del informe:
- la herramienta de IA escribió la mayor parte del código, las pruebas y los documentos;
- el estudiante definió la idea del eco, impuso las restricciones de honestidad, revisó y aprobó cada etapa y eligió las herramientas;
- añade qué revisaste línea por línea y qué ejecutaste en persona.

---

**Criterio para darse por preparado:** responder las 11 preguntas sin leer, señalar el archivo de cada respuesta y nombrar al menos una limitación real (sin teléfono, sin webcam, emulador sin OpenCL).
