# Fundamento técnico

> Volver al [README](../../codigo/README.md) · Correspondencia con clase: [CORRESPONDENCIA_CLASE.md](CORRESPONDENCIA_CLASE.md) · Pruebas: [PRUEBAS.md](PRUEBAS.md)

Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev.

El programa tiene dos modos: **A. eco temporal con boceto** (modo principal, Etapas 1 a 3 de la Parte I del proyecto integrador) y **B. siluetas** (versión del interciclo, experimental). Los resultados citados como T17–T39 son pruebas reales descritas en [PRUEBAS.md](PRUEBAS.md); las mediciones de rendimiento están en [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md) y [ETAPA3_VTK.md](ETAPA3_VTK.md).

## A. Modo eco con boceto (Etapa 1 del integrador)

![Original | preset de referencia en color | eco con boceto, fotograma 100 de la demostración](../../figuras/resultados_etapa1_original_referencia_boceto_t100.png)

### A.1 Qué se tomó de la referencia

En el vídeo de Fernanfloo todas las copias son translúcidas, incluida la delantera, y el fondo no se recorta. Eso es compatible con un promedio de fotogramas completos grabados con la cámara fija, no con siluetas segmentadas. N = 5 capas y Δ = 2 fotogramas son plausibles por el análisis fotograma a fotograma, pero no están demostrados: el proyecto los usa como valores por defecto (preset de referencia, tecla `r`) y los deja configurables.

### A.2 Eco temporal

$$O(x,y,t) = \sum_{k=0}^{N-1} w_k \, S(x,y,t-k\Delta), \qquad \sum_{k=0}^{N-1} w_k = 1$$

- S es el fotograma original (Boceto = 0) o su boceto (Boceto = 1).
- Pesos: $w_0 = \alpha$ ("Peso actual") y $w_k = (1-\alpha)/(N-1)$ para los ecos. Con $\alpha = 1/N$ todos pesan igual; el preset de referencia es N = 5, Δ = 2, α = 0,2.
- Es una convolución en el tiempo con el kernel temporal $h[n] = \sum_k w_k\,\delta[n-k\Delta]$.
- **Fondo estable.** Si la cámara no se mueve, $S(x,y,t) = B(x,y)$ en todos los fotogramas y $O = B\sum_k w_k = B$. T19 lo mide: diferencia 0 en color y en boceto.
- **Copia aislada.** Donde solo está la copia k, $O = w_k S + (1-w_k)B$: su opacidad es $w_k$. Donde se solapan copias, los pesos se suman. T20: opacidades medidas 0,600 y 0,100 con α = 60 %.
- **Ruido.** Si el ruido de cada fotograma es independiente con desviación σ, en el fondo de salida queda $\sigma\sqrt{\sum_k w_k^2}$: con 5 pesos iguales, $\sigma\sqrt{0{,}2} = 0{,}45\,\sigma$ (T19: 0,44).
- **Inicio del vídeo.** Mientras faltan las capas más antiguas, cada peso se divide entre la suma de los disponibles, así la suma sigue valiendo 1 y el fondo no se oscurece. Si α = 0 y todavía no hay ecos, se muestra el fotograma actual.
- **Búfer.** Una `deque` guarda $L = (N-1)\Delta + 1$ capas: se añade al final y se descarta por el inicio. Memoria, con $b = M \times N \times k$ de la Unidad 1: $L \cdot M \cdot N \cdot 3$ bytes. Con los valores por defecto a 640×480 son 9 × 921 600 B ≈ 8,3 MB; el máximo (N = 9, Δ = 10) son 81 capas, unos 75 MB. T18 comprueba que el búfer nunca pasa de L.
- **Aparición y desaparición.** Cuando el sujeto se detiene, la copia k lo alcanza kΔ fotogramas después: la cola dura $(N-1)\Delta/\text{fps} = 8/30 \approx 0{,}27$ s.
- La suma se hace en coma flotante con un solo redondeo final a 8 bits. T18: cada capa es el fotograma t − kΔ, con un error máximo de 0,5 niveles.

### A.3 Boceto de cada fotograma: cuatro filtros y un kernel propio

Sobre el gris Y del fotograma:

1. **Filtro 1, CLAHE** (Ejemplo 5): ecualización por celdas de 8×8, $s = (L-1)\,\mathrm{CDF}(r)$ con el histograma recortado al límite c. Iguala el contraste local. Con una escena iluminada de forma desigual ($I = L \cdot R$), el trazo de la zona oscura se acerca al de la clara: T22, cociente oscura/clara 0,49 → 0,69. El recorte también limita la ganancia: con c = 2,0 casi no estira un histograma de solo dos niveles.
2. **Filtro 2, mediana** (Ejemplo 5): ventana m×m. Quita el ruido impulsivo, que el kernel de bordes convertiría en puntos sueltos. T22: 3113 → 0 píxeles de trazo.
3. **Filtro 3, bilateral** (Tomasi y Manduchi, 1998): $w(p,q) = e^{-\lVert p-q\rVert^2/2\sigma_s^2}\, e^{-(I_p-I_q)^2/2\sigma_c^2}$, con diámetro d, $\sigma_s = d/3$ (la relación radio = 1,5σ que usa OpenCV) y $\sigma_c = 30$. Promedia diferencias pequeñas (texturas) y no mezcla las grandes (contornos). T22: el trazo de una textura baja de 3360 a 0 píxeles y el de un borde fuerte se conserva (122 → 127).
4. **Filtro propio, kernel DoG con `filter2D`**: $h = G_{\sigma_1} - G_{\sigma_2}$ muestreado en k×k, con $\sigma_2 = (k-1)/6$ (3σ llega al borde de la ventana) y $\sigma_1 = \sigma_2/1{,}6$. Cada gaussiana se normaliza para sumar 1. La respuesta es $E = h * Y$.
   - $\sum h = 0$: en una zona plana la respuesta es 0, como en una derivada. T21: menos de $10^{-5}$.
   - Es un pasa banda: $H(\omega) = e^{-\sigma_1^2\omega^2/2} - e^{-\sigma_2^2\omega^2/2}$ vale 0 en ω = 0 (nivel medio) y tiende a 0 en frecuencias altas (ruido). Su máximo está en $\omega^* = \sqrt{2\ln(\sigma_2^2/\sigma_1^2)/(\sigma_2^2-\sigma_1^2)}$.
   - Con razón 1,6, el DoG aproxima al laplaciano de la gaussiana (Marr y Hildreth, 1980): los bordes están en los cruces por cero de la segunda derivada. Por eso tiene forma de sombrero mexicano, con centro positivo y periferia negativa.
   - En el lado oscuro de un borde, la gaussiana estrecha promedia más oscuro que la ancha, así que $E < 0$. T21, borde 60 | 180 con k = 11: −8,61 en el lado oscuro y +8,61 en el claro; con la mitad de contraste, la mitad de respuesta, porque el filtro es lineal.
   - Coste: k² multiplicaciones por píxel en la convolución directa (OpenCL, y la CPU con k ≤ 7); con k ≥ 9 la CPU usa la DFT (ver la tabla de funciones más abajo). Junto con el bilateral, k es el control de carga de la Etapa 2.
   - **Peso g (Etapa 5, barrita «Peso DoG» = g × 10):** $h' = g\,h$. Por linealidad, $E' = g\,E$: no cambia la forma del filtro (la fija k) ni su suma cero, solo la amplitud. En el trazo, $\min(255, 50 \max(0, -gE-\tau)) = \min(255, 50g \max(0, -E-\tau/g))$: el umbral efectivo baja a τ/g, la pendiente sube a 50g y el negro llega en $-E \ge (5{,}1+\tau)/g$. Con g = 1 (valor por defecto) los coeficientes y el boceto son idénticos a los anteriores. T45: diferencia 0 con g = 1, respuesta exactamente doble con g = 2 y píxeles de trazo 14 285 / 16 431 / 18 585 con g = 0,5 / 1 / 2.
5. **Trazo** (manipulación de píxeles): $D = \min(255,\; 50 \cdot \max(0,\, -E-\tau))$, donde τ es "Trazo". T22 comprueba la rampa exacta.
6. **Filtro 4, morfología** (Ejemplo 7): dilatación de D con un elemento elíptico s×s, que da el grosor del lápiz. T22: área del trazo de una línea 293 / 493 / 705 / 917 píxeles con s = 1 / 3 / 5 / 7.
7. **Papel y color**: $P = \mathrm{NOT}\,D = 255 - D$; base $B = c\,I + (1-c)\cdot 255$ ("Color"); boceto $S = B \cdot P / 255$. Multiplicar oscurece como el grafito: con P = 0 sale negro y con P = 255 queda la base.

Con cada filtro en su valor mínimo, esa etapa copia su entrada sin cambios (T22). Así se puede mostrar qué aporta cada uno; la ventana `Depuracion` enseña las seis etapas.

![Filas: CLAHE, mediana, bilateral, morfología. Columnas: entrada, trazo sin el filtro, trazo con el filtro](../../figuras/resultados_etapa1_filtros_sin_con.png)

### A.4 Por qué primero el boceto y después el eco

La salida es $\sum_k w_k\,\mathrm{Boceto}(I(t-k\Delta))$ y no $\mathrm{Boceto}(\sum_k w_k\, I(t-k\Delta))$:

- El fondo sigue estable: el boceto de un fondo que no cambia es el mismo en todas las capas, y los pesos suman 1.
- Cada eco conserva su trazo, con opacidad $w_k$. En el orden contrario, el borde de una copia translúcida tiene contraste $w_k C$, su respuesta DoG baja a $w_k E$ y el umbral τ la borra. T23: oscuridad en la zona de los ecos 30,6 frente a 12,1.
- Promediar las capas reduce el parpadeo del trazo que causa el ruido del sensor. T19: 0,45 veces el de una sola capa.
- El boceto se calcula una vez por fotograma; el eco solo suma capas ya calculadas.

### A.5 Limitaciones del modo eco

- La cámara debe estar fija: si se mueve, todo el fotograma deja eco, también el fondo.
- Con α bajo, el sujeto actual se ve translúcido, como en la referencia. "Peso actual" lo hace más sólido a costa de ecos más tenues.
- Un cambio de luz no rompe el efecto, porque no hay segmentación, pero durante (N − 1)Δ fotogramas se mezclan el brillo anterior y el nuevo.
- El boceto depende de la nitidez. Una imagen borrosa da trazos débiles (subir el kernel o bajar τ) y una escena con mucho detalle da muchos trazos (subir τ).
- Todo lo que se mueve deja eco, también objetos pequeños y rápidos como los proyectiles de la demostración.
- Las cifras salen de escenas sintéticas e imágenes fijas del repositorio. El modo eco todavía no se ha probado con la webcam.
- Android es la Etapa 4.

### A.6 Pipeline dual CPU / OpenCL (Etapa 2)

**Un solo código, dos contenedores.** `bocetar()` y `procesar()` están escritos una vez en la plantilla `EcoBocetoT<M>` y se compilan dos veces: con `M = cv::Mat` (pipeline CPU, `EcoBoceto`) y con `M = cv::UMat` (pipeline GPU, `EcoBocetoOCL`). Las funciones de OpenCV reciben `InputArray`/`OutputArray`. Con un `UMat` y OpenCL activo (`cv::ocl::setUseOpenCL(true)`), cada función busca su versión OpenCL (`CV_OCL_RUN` en el código de OpenCV) y, si no la tiene o sus condiciones no se cumplen, ejecuta la de CPU sobre la misma memoria: es la *API transparente* (T-API). Los parámetros viven en `ParametrosEco`, que heredan las dos clases, así CPU y OpenCL usan exactamente los mismos valores, kernels y pesos. Como el código es el mismo, la equivalencia funcional se cumple por construcción; las diferencias que quedan vienen de cómo implementa OpenCV cada función (redondeos, orden de las sumas), y se miden etapa por etapa.

**Qué se mide en cada fotograma I** (`std::chrono::steady_clock`):

- CPU: T_CPU = `procesar(I)`. La imagen ya está en RAM, no hay transferencias.
- OpenCL: T↑ = `I.copyTo(u)` + `ocl::finish()` (RAM → VRAM); T_núcleo = `procesar(u)` + `ocl::finish()`; T↓ = `resultado.copyTo(Mat)` (VRAM → RAM, lectura bloqueante); T_OpenCL = T↑ + T_núcleo + T↓.
- `ocl::finish()` es obligatorio: una función con `UMat` solo encola kernels en la cola OpenCL y vuelve enseguida. Sin esperar, el reloj mediría el tiempo de encolar, no el de procesar.
- Speedup del núcleo S_n = T_CPU / T_núcleo y speedup total S_t = T_CPU / T_OpenCL. Como 1/S_t = 1/S_n + (T↑ + T↓)/T_CPU, siempre S_t < S_n, y aunque el núcleo fuera instantáneo el speedup total no pasaría de T_CPU / (T↑ + T↓): es la ley de Amdahl con la transferencia como parte que no se acelera.
- Ancho de banda efectivo de una transferencia: B = 3·M·N bytes / T↑ (o T↓). Se compara con el del enlace PCIe del equipo.
- FPS del pipeline = 1000 / T̄ (ms). No incluye leer la cámara ni dibujar la ventana.

**Calentamiento y compilación JIT.** El primer uso de cada kernel OpenCL lo compila el driver, o lo carga de la caché de OpenCV (`~/.cache/opencv/4.x/opencl_cache`). En `filter2D` los coeficientes del DoG van como constantes en las opciones de compilación del programa (`ocl_filter2D` en `filter.dispatch.cpp`), así que cada tamaño de kernel nuevo es un programa nuevo: al mover la barrita del kernel en modo OpenCL, el primer fotograma con cada tamaño tarda más. Por eso el primer fotograma se informa aparte y se descartan max(30 fotogramas, capacidad del búfer, 1 s de carga continua) antes de medir.

**Funciones del pipeline y su versión OpenCL** (código fuente de OpenCV 4.14, comprobado con mediciones por etapa):

| Etapa | Función | ¿Corre en OpenCL? | Condición o detalle |
|---|---|---|---|
| gris, papel | `cvtColor` | Sí | |
| 1 | `CLAHE::apply` | Sí | 8 bits, un canal; si el tamaño no es múltiplo de las 8×8 teselas, el borde se extiende en la GPU |
| 2 | `medianBlur` | **Solo con ventana 3 o 5** | `ocl_medianFilter` exige `m == 3 \|\| m == 5`; con 7 a 15 la T-API baja la imagen, calcula en CPU y la sube |
| 3 | `bilateralFilter` | Sí | 8 bits |
| propio | `filter2D` (DoG) | Sí, convolución directa | En CPU, para k² ≥ 50 (k ≥ 9) OpenCV hace la correlación con la DFT: mismo resultado, otro algoritmo |
| trazo | `convertTo`, `threshold` | Sí | |
| 4 | `morphologyEx` (dilatación) | Sí | borde constante por defecto y ancla centrada |
| papel, boceto | `bitwise_not`, `multiply`, `convertTo` | Sí | |
| eco | `clone`, `convertTo`, `addWeighted` | Sí | |
| — | `kernelDoG`, `getStructuringElement` | CPU | unos pocos coeficientes que viajan como argumentos del kernel |

**IPP en la CPU.** Con un `Mat`, OpenCV prueba primero la biblioteca IPP de Intel para el bilateral. IPP decide cuántos hilos usar con `ippiSuggestThreadsNum` = (M·N·bytes·2) / caché L2, con tope en los hilos de OpenCV. Con 1,25 MB de L2 por núcleo (i7-11370H) eso da 1 hilo a 640×480 y a 1280×720, y 3 a 1920×1080. El bilateral es caro en cálculo, no en memoria, así que queda casi secuencial, mientras la implementación propia de OpenCV reparte el trabajo en los 8 hilos (TBB). Por eso el benchmark mide la CPU de dos formas, con IPP (OpenCV por defecto) y sin IPP (`cv::ipp::setUseIPP(false)` u `OPENCV_IPP=disabled`), y calcula el speedup contra la más rápida: así no se infla a favor de la GPU. Además, con d = 5 IPP redondea distinto, y eso explica una diferencia mayor contra OpenCL en esa configuración.

**Equivalencia esperada.** CLAHE y el bilateral en OpenCL redondean distinto en unos pocos píxeles (±1 o 2 niveles). El kernel DoG multiplica una diferencia δ en un píxel por como mucho h(0,0) (0,089 con k = 11; 0,45 con k = 5), y la rampa del trazo por G = 50. En el trazo: |ΔD| ≤ G · h(0,0) · δ ≈ 4,5·δ con k = 11. El eco reparte cada capa con su peso w_k (0,2), así que en la salida la diferencia baja de nuevo. Solo cambian los píxeles cerca del umbral τ, por eso el error medio es mínimo aunque el máximo llegue a algunas decenas de niveles con kernels pequeños.

**Memoria y OpenCL perezoso.** La aplicación no toca OpenCL hasta que se elige (barrita `OpenCL` o `--opencl`). Así, en modo CPU el proceso no carga el runtime de NVIDIA ni reserva VRAM, y la memoria de cada modo se puede comparar ejecutando la aplicación dos veces.

### A.7 Vista 3D con VTK (Etapa 3)

La salida del efecto (un `Mat` BGR en la RAM; con OpenCL, después de la única bajada desde la VRAM) se muestra como textura de un objeto 3D en una ventana `cv::viz::Viz3d`. La explicación completa, con matrices, tablas y verificación, está en [ETAPA3_VTK.md](ETAPA3_VTK.md), sección 4.

**Decisiones:**
- **Plano:** `viz::WImage3D` (`setImage` en cada fotograma).
- **Prisma:** `viz::WMesh` con 24 vértices, sus coordenadas de textura (s, t) y una sola textura para las seis caras. `viz` no permite cambiar la textura de una malla, así que en cada fotograma se crea una con la misma geometría: una copia de la imagen en vez de seis.
- **Iluminación apagada:** el color en pantalla es exactamente el del texel.
- **Convención de OpenCV en todo** (x a la derecha, y hacia abajo, z hacia adelante). Así la cámara de VTK es la cámara pinhole de la Unidad 1:
  - K = [[f, 0, c_x], [0, f, c_y], [0, 0, 1]], con f = (H/2) / tan(15°);
  - cada cara se proyecta con la homografía H = K [r₁ r₂ t'] A, donde A lleva el píxel (u, v) de la imagen al punto ((u + ½)/W − ½)·a, ((v + ½)/H − ½)·b de la cara.
- **Poses:** las caras son transformaciones afines rígidas [R_i | c_i] con det R_i = +1 y z_i hacia adentro. El objeto gira con R_y(θ), θ = ω·t (tiempo real, no por fotograma). La cámara se construye como `viz::makeCameraPose`.
- **Planos de recorte:** VTK los calcula con los límites de lo visible. Un cubo invisible del tamaño de lo que barre el objeto al girar evita que se corte.
- **Rendimiento:** la copia a la textura cuesta menos de 1 ms. El costo real está en dónde dibuja VTK. En este portátil Optimus, la Intel integrada dibuja por defecto y deja ociosa a la NVIDIA, que baja de energía. Con PRIME, la NVIDIA procesa y dibuja y los FPS reales suben de 25 a 72.


## B. Modo siluetas (interciclo, experimental)

**Sistema de generación de estelas temporales mediante segmentación y análisis de movimiento en vídeo utilizando OpenCV.** Se conserva tal como quedó en el interciclo (`--modo siluetas`).

![Original (izquierda) y composición con estelas (derecha), fotograma 100 de la demostración](../../figuras/resultados_comparacion_esquiva_t100.png)

### B.1 Objetivos

**General.** Desarrollar en C++17 con OpenCV un sistema que, a partir de vídeo de una webcam o de un archivo, genere automáticamente estelas temporales de un sujeto en movimiento: varias copias semitransparentes de sus posiciones anteriores que se desvanecen con el tiempo, con el sujeto actual nítido y el fondo intacto.

**Específicos.**

1. Adquirir vídeo con `VideoCapture` desde webcam o archivo, validando la entrada.
2. Obtener un fondo de referencia promediando fotogramas de la escena vacía.
3. Segmentar el cuerpo completo del sujeto: resta con el fondo, umbral, limpieza morfológica, relleno y filtrado por área.
4. Guardar un historial acotado de siluetas con su máscara y su marca temporal.
5. Componer las siluetas con una transparencia que depende de su antigüedad y dejar encima el sujeto actual.
6. Ofrecer controles (trackbars y teclas), vistas de depuración y exportación de vídeo.
7. Verificar el sistema con pruebas automáticas reproducibles que no requieran cámara.

### B.2 Descripción del problema

El efecto de referencia (una persona que "esquiva balas" y deja copias translúcidas de sí misma) suele hacerse en un editor de vídeo recortando a la persona fotograma a fotograma. Aquí debe hacerse de forma automática y en tiempo real. El problema central es separar en cada fotograma **qué píxeles son del sujeto y cuáles del fondo**: si se mezclaran fotogramas completos, el resultado sería una imagen borrosa en la que el sujeto actual también se vuelve transparente. Solo las siluetas deben repetirse.

Supuesto de trabajo de esta primera versión: **cámara fija y fondo estático**.

### B.3 Fundamentos de formación y procesamiento de imágenes

- **Formación.** La cámara proyecta la escena 3D sobre el sensor (modelo estenopeico, Unidad 1, apartado 1.3). El sensor **muestrea** la imagen en una rejilla de M × N píxeles y **cuantifica** cada valor; con 8 bits por canal hay 2⁸ = 256 niveles (Unidad 1, apartado 1.4).
- **Representación.** Un fotograma es una matriz `cv::Mat` de tipo `CV_8UC3` (M × N × 3, en orden BGR en OpenCV). Una máscara es `CV_8UC1`: 255 = sujeto, 0 = fondo.
- **Almacenamiento.** Según `b = M × N × k` (Unidad 1), cada estela guarda M × N × 3 bytes de silueta y M × N de máscara (4·M·N bytes: 1,23 MB a 640×480) y, dentro de su recuadro, el color ya preparado (3 bytes por píxel) y la opacidad (4 bytes, `float`). En el peor caso (recuadro = imagen completa) son 11·M·N bytes, 3,4 MB a 640×480: unos 20 MB con 6 estelas (valor inicial) y 169 MB con el límite duro de 50.
- **Vídeo con cámara fija.** Un píxel del fondo solo cambia por el ruido del sensor (y por cambios de luz). Por eso la diferencia con un fondo de referencia identifica al sujeto.
- **Ruido.** Se modela como ruido gaussiano aditivo; un suavizado gaussiano 5×5 (Ejemplo 6) reduce su varianza antes de restar.

### B.4 Detección de movimiento frente a segmentación del sujeto

| | Detección de cambios (Ejemplo 5) | Segmentación por resta con el fondo (este proyecto) |
|---|---|---|
| Operación | `absdiff(fotograma_t, fotograma_t−1)` | `absdiff(fotograma_t, fondo)` |
| Qué marca | Píxeles que **cambiaron** entre dos fotogramas: los bordes delantero y trasero del movimiento | Píxeles que **no son fondo**: el cuerpo completo |
| Sujeto quieto | Desaparece | Se sigue detectando |
| Interior de color uniforme | No se detecta (no cambia) | Se detecta |

Medición real (prueba T14, rectángulo de 40 px de ancho que avanza 8 px por fotograma): IoU medio con la máscara verdadera = **0,964** para la resta con el fondo (0,995 sin Canny, que añade ~1 px de borde) y **0,167** para la diferencia entre fotogramas consecutivos. El valor 0,167 coincide con el teórico: la diferencia consecutiva solo cubre una franja de 8 px dentro del sujeto (intersección 8 × 80 = 640 px) y otra fuera (unión 48 × 80 = 3840 px), y 640 / 3840 = 0,167.

![Verdad | resta con el fondo | absdiff consecutivo](../../figuras/resultados_segmentacion_vs_absdiff_t15.png)

### B.5 Algoritmo

Por cada fotograma `F` (función `GeneradorEstelas::procesar`):

1. **Validación.** Solo se aceptan imágenes `CV_8UC3` no vacías.
2. **Suavizado.** `GaussianBlur(F, Fs, 5×5)`.
3. **Calibración del fondo** (solo al inicio o al pulsar `f`). Con cámara se esperan 3 s para que la persona salga del encuadre; después se promedian 30 fotogramas: `B = (1/30) Σ Fⱼ` (`accumulate` y `convertTo`). El fondo se suaviza igual que cada fotograma.
4. **Diferencia y umbral.** `D(p) = max_c |Fs_c(p) − B_c(p)|`, el mayor cambio entre los canales B, G y R, de modo que un cambio solo de color también cuenta. `M(p) = 255` si `D(p) > umbral`.
5. **Apertura** (Ejemplo 7) con un elemento elíptico de tamaño `Kernel`: quita puntos sueltos.
6. **Bordes nuevos (Canny).** Se aplica `Canny` al fotograma y al fondo (umbrales `Canny` y 2·`Canny`) y se conservan los bordes que no están en el fondo (con 2 px de tolerancia) y que quedan cerca de lo ya detectado (a menos de un décimo del ancho de la imagen, medido con `distanceTransform`). Se suman a la máscara: marcan el contorno y los rasgos de una cara cuyo color se parece a la pared. Canny reúne el suavizado gaussiano y el gradiente de Sobel del Ejemplo 6, más la supresión de no máximos y la histéresis.
7. **Cierre** con el mismo elemento: une las partes del cuerpo, y los bordes con las regiones.
8. **Cuerpo completo.** `findContours(RETR_EXTERNAL)` + `drawContours(FILLED)` rellenan el contorno exterior de cada región; así se tapan los huecos interiores.
9. **Filtrado por área.** `connectedComponentsWithStats` mide cada región y se descartan las menores al 0,2 % de la imagen (ruido u objetos diminutos, como los proyectiles de la demostración). Las regiones se conservan recorriendo los píxeles con `Mat::at`; sus estadísticas dan también el recuadro del sujeto.
10. **Relleno vertical** (opcional, barrita `Relleno`): en cada columna se rellena desde lo más alto hasta lo más bajo del sujeto.
11. **Preparación de cada estela nueva** (una sola vez y solo dentro de su recuadro): *Borroso* y *Difuminado* (sección 6).
12. **Historial** (sección 7) y **composición** (sección 6).

**Cuando la piel se parece a la pared.** Con la webcam del portátil, la cara del usuario (piel clara frente a una pared crema) quedó como un hueco en la máscara. El color no superaba el umbral, el hueco se abría por un costado (el relleno de contornos no lo tapaba) y las estelas se pintaban sobre la cara. La prueba T16 reproduce el caso con una cara que difiere 25 niveles del fondo (umbral 35):

- Sin ayudas se detecta el 0 % de la cara; con los bordes de Canny, el 100 % (IoU 0,976).
- Con cabello oscuro encima, el relleno vertical solo también la recupera (100 %).
- Sin cabello encima, el relleno no recupera nada (0 %) y Canny sí (100 %).

El relleno viene apagado porque en la demostración, con los brazos abiertos, unió un proyectil pegado al torso con los pies y el IoU de la persona bajó de 0,923 a 0,588.

![Con cabello: sin ayudas | con Canny. Sin cabello: solo relleno | con Canny (prueba T16)](../../figuras/resultados_cara_camuflada.png)

En paralelo se calcula `absdiff` con el fotograma anterior (como en el Ejemplo 5) solo para mostrarlo en la ventana de depuración.

### B.6 Composición alfa

Sea `Fₜ` el fotograma actual y `Mₜ` su máscara. Cada estela `i` aporta un color `Cᵢ`, una opacidad por píxel `Oᵢ(p)` entre 0 y 1 y un alfa por antigüedad `αᵢ`. Las estelas se recorren de la más antigua a la más reciente:

```
S₀ = Fₜ                                                   (base: fondo estable + escena actual)
Sᵢ(p) = wᵢ(p) · Cᵢ(p) + (1 − wᵢ(p)) · Sᵢ₋₁(p),   wᵢ(p) = αᵢ · Oᵢ(p)
Salida(p) = Fₜ(p) si Mₜ(p) = 255,  Sₖ(p) en otro caso      (sujeto actual opaco encima)
```

En código: `blendLinear(color, zona, pesos, 1 − pesos, zona)` dentro del recuadro de cada estela y, al final, `frame.copyTo(salida, mascaraActual)`.

**Borroso y Difuminado.** Al guardar una estela con silueta `Eᵢ` y máscara `Mᵢ` se calculan `Cᵢ` y `Oᵢ`, con r = max(Borroso, Difuminado):

- `Oᵢ = GaussianBlur(Mᵢ / 255)` con radio r. Con r = 0 es la máscara binaria; con r > 0 el contorno baja de 1 a 0 de forma gradual y la estela se funde con el fondo.
- `Cᵢ = GaussianBlur(Eᵢ) / GaussianBlur(Mᵢ / 255)` (desenfoque normalizado). La silueta guardada es negra fuera del cuerpo: un desenfoque simple oscurecería el contorno, mientras que al dividir entre la máscara desenfocada solo se promedian píxeles del sujeto. Dentro de la silueta, `Cᵢ` es la silueta nítida (Borroso = 0) o desenfocada con radio Borroso; fuera, el color se extiende con radio r para que el contorno suave tenga color.

Con Borroso = Difuminado = 0, `Oᵢ` es la máscara binaria y la fórmula es la mezcla alfa clásica dentro de la silueta. Medición (T15): con borde duro hay 0 columnas de transición en el contorno y con Difuminado 10 hay 7; no aparece halo oscuro (el canal R del contorno nunca baja del fondo: mínimo 149,5 para un fondo de 150); con Borroso 8 el ruido dentro de la estela baja de 2,81 a 1,84.

![Borde duro, Difuminado 10 y Borroso 8 (prueba T15, ampliado 3 veces)](../../figuras/resultados_borde_duro_difuminado_borroso.png)

- Fuera de las estelas y de su contorno la salida es **idéntica** al fotograma actual: el fondo no se duplica ni se difumina (T06: diferencia máxima 0 en 55 829 píxeles).
- Las estelas nuevas se dibujan después de las antiguas y quedan encima.
- El sujeto actual se copia al final, nítido, y no lo tapa ninguna estela (T07: diferencia 0 aunque haya 5151 píxeles de estelas debajo).
- Se usa el fotograma actual como base, y no la imagen del fondo de referencia, para que la escena siga viva (luz, objetos) y para que un hueco en la máscara del sujeto actual no muestre el fondo vacío.

**Transparencia según la antigüedad** (progresión lineal):

```
αᵢ = (Intensidad / 100) · (1 − edadᵢ / (N · s))
edadᵢ = fotograma actual − fotograma en que se guardó la estela
N = máximo de estelas,  s = separación en fotogramas
```

La estela recién guardada vale `Intensidad` y llega a 0 justo cuando se descarta, así que se desvanece sin saltos. Medición real (T05, Intensidad 80, N = 4, s = 6, Borroso y Difuminado en 0): α teórico 0,60 / 0,40 / 0,20 para edades 6 / 12 / 18, y el mismo valor medido en los píxeles de la imagen compuesta.

### B.7 Buffer temporal

- Estructura `Estela { silueta, mascara, fotograma, tiempoMs, caja, color, opacidad }`; los tres últimos son el recuadro y el resultado de Borroso y Difuminado. La silueta guarda solo los píxeles del sujeto (`frame.copyTo(silueta, mascara)` deja el resto en negro), así que aunque hubiera un error de composición no podría copiarse el fondo.
- Contenedor `std::deque<Estela>`: se agrega al final (`push_back`) y se descarta por el inicio (`pop_front`).
- Se guarda una silueta cada `s` fotogramas (parámetro **Separacion**), y solo si hay sujeto. Así las siluetas no se amontonan: a 30 fps y s = 6 hay 5 siluetas por segundo.
- Se descarta una estela cuando su edad llega a `N · s` o cuando hay más de `N`. El tamaño nunca supera `N` (T04), y `N` se limita a 50 aunque el trackbar o el código pidan más (T08 prueba 1000).
- Si el sujeto sale de la escena no se guardan siluetas nuevas y las existentes se desvanecen solas por su edad.

### B.8 Parámetros

| Trackbar | Rango | Inicial | Efecto |
|---|---|---|---|
| Umbral | 0–255 | 35 | Diferencia mínima con el fondo. Bajo: más ruido; alto: huecos en el cuerpo |
| Kernel | 0–31 (se usa impar ≥ 1) | 7 | Tamaño de la apertura/cierre |
| Canny | 0–100 | 30 | Umbral bajo de Canny para los bordes nuevos (el alto es el doble); 0 = apagado |
| Relleno | 0–1 | 0 | Relleno vertical por columnas |
| Estelas | 0–20 | 6 | N, máximo de siluetas anteriores (0 = sin estelas) |
| Separacion | 0–30 (se usa ≥ 1) | 6 | s, fotogramas entre siluetas |
| Intensidad | 0–100 | 70 | Opacidad (%) de la estela más reciente |
| Borroso | 0–30 | 5 | Radio del desenfoque de cada estela |
| Difuminado | 0–30 | 10 | Radio del contorno suave de cada estela |
| Efecto | 0–1 | 1 | Activa o desactiva la composición |

Umbral, Kernel, Canny y Relleno están en la ventana `Depuracion`, junto a la máscara; el resto, en `Composicion`.

### B.9 Limitaciones

Estas limitaciones se derivan del diseño. La webcam integrada del portátil se probó (apertura, velocidad, calibración y una sesión de unos 10 minutos), pero la calidad del efecto con una persona real no se midió con números (ver [PRUEBAS.md](PRUEBAS.md)).

- **Cámara móvil.** Si la cámara se mueve, toda la imagen difiere del fondo y la máscara cubre todo. Hace falta trípode o apoyo fijo.
- **Iluminación y exposición automática.** Las webcams reajustan exposición y balance de blancos cuando alguien entra en la escena; el cambio global aparece como "sujeto". Con la webcam del portátil, el brillo medio pasó de 58 a 112 en los primeros 3 s mientras la exposición se ajustaba; por eso se espera antes de calibrar. Se mitiga recalibrando (`f`), subiendo el umbral o fijando la exposición de la cámara.
- **Calibrar con la persona dentro.** Si el fondo se captura con la persona en la imagen, al moverse queda una mancha fija donde estaba. Hay que salir del encuadre y pulsar `f`.
- **Sombras.** La sombra de la persona difiere del fondo, se segmenta como sujeto y deja estelas de sombra.
- **Oclusiones y cambios en la escena.** Un objeto que se mueve (una silla) pasa a ser "sujeto" hasta recalibrar.
- **Ropa o piel parecida al fondo.** Produce huecos. El relleno de contornos tapa los interiores; Canny recupera los que tienen bordes (contorno, ojos, boca) y el relleno vertical los que quedan entre el cabello y el cuerpo. Una zona sin bordes y sin nada encima y debajo puede seguir faltando.
- **Canny agranda un poco la máscara** (~1 px de borde): el IoU del rectángulo de prueba baja de 0,995 a 0,958. Rellenar de más casi no se nota en la composición (es fondo sobre fondo).
- **Relleno vertical.** Supone una persona erguida: con los brazos abiertos o un objeto pegado al costado rellena hasta los pies (en la demostración el IoU de la persona bajó de 0,923 a 0,588). Por eso viene apagado.
- **El relleno también tapa huecos reales** (un brazo en jarra): se copia un poco de fondo dentro de la estela. Como el fondo es estático, se mezcla fondo con fondo y apenas se nota.
- **Movimiento rápido.** Con una cámara real el desenfoque de movimiento deja bordes semitransparentes; las estelas muestran posiciones discretas, no un trazo continuo.
- **Objetos pequeños.** Una región menor al 0,2 % de la imagen se descarta, también si es una persona muy lejana.
- **Calibración.** La escena debe estar vacía en los primeros fotogramas (archivo) o 3 s después de arrancar (cámara).
- **Borroso y Difuminado se aplican al guardar cada estela.** Al mover esas barritas cambian las estelas nuevas; las existentes conservan el valor con que se guardaron hasta desaparecer (N·s fotogramas, poco más de un segundo con los valores iniciales).
- **Ventanas en Wayland.** Con la plataforma Wayland nativa de Qt, OpenCV 5 mostraba la imagen en 1×1 (medido con `getWindowImageRect`); el programa usa XWayland. Un equipo Wayland sin XWayland vuelve a la plataforma nativa y puede mostrar mal las ventanas.
- **OpenCV 4.** El código evita funciones que cambiaron de módulo en OpenCV 5 (como `contourArea`), pero solo se compiló y probó con OpenCV 5.0.0.

### B.10 Posibles mejoras

1. Eliminar sombras con HSV (Ejemplo 3): una sombra baja el brillo V pero conserva aproximadamente el tono H y la saturación S del fondo.
2. `BackgroundSubtractorMOG2` como modo alternativo, con tasa de aprendizaje 0 después de entrenar para no absorber a una persona quieta.
3. Guardar también la silueta y la máscara solo dentro del recuadro (hoy solo el color y la opacidad lo están) para ahorrar memoria.
4. Desvanecimiento exponencial o un tinte de color distinto por estela.
5. `cv::UMat` (OpenCL), según el tutorial del docente, para resoluciones altas.
6. Un modelo neuronal de segmentación de personas, solo si se necesita trabajar con cámara en movimiento.
