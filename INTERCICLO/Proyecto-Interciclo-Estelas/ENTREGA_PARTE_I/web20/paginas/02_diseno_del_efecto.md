# Diseño del efecto

## 4. Fundamentos

- **Ecualización adaptativa con límite de contraste (CLAHE).** Ecualiza el histograma por bloques y limita la pendiente de la función de transferencia para no amplificar el ruido [8], [9].
- **Filtro de mediana.** Elimina el ruido impulsivo conservando los bordes [10].
- **Filtro bilateral.** Promedia vecinos con un peso espacial y otro de similitud de intensidad: suaviza las texturas y respeta los contornos [1].
- **Detección de bordes.** El laplaciano de una gaussiana (LoG) localiza los bordes en los cruces por cero, y una diferencia de gaussianas (DoG) con razón de σ ≈ 1,6 lo aproxima [2]. Las variantes de DoG con umbral suave se usan para estilizar imágenes como dibujos [3].
- **Morfología matemática.** La dilatación con un elemento estructurante ensancha las regiones brillantes [11].
- **OpenCL.** Es un estándar para programar CPU, GPU y otros aceleradores con kernels que se encolan de forma asíncrona [4], [13].
- **OpenCV en tiempo real.** La biblioteca ofrece visión por computador en tiempo real, con aceleración por GPU y soporte para móviles [5].
- **T-API de OpenCV.** `cv::UMat` ejecuta las funciones en OpenCL cuando hay un dispositivo y hay versión OpenCL de la función, y en la CPU en caso contrario [14].
- **Proyección y texturizado.** El modelo de cámara pinhole y las transformaciones afines [R|t] describen la proyección de superficies 3D [6], [7]. VTK implementa el render con OpenGL [12] y OpenCV lo expone en el módulo `viz` [15].
- **Android.** El código nativo se integra con JNI [16]. Desde Android 12, las librerías del fabricante, como `libOpenCL.so`, deben declararse con `<uses-native-library>` [17]. La integración de OpenCV, OpenCL y JNI en Android sigue el tutorial del docente [19].

## 7. Diseño matemático del efecto

### 7.1 Eco temporal

Cada capa es el boceto (o el fotograma original) de un instante anterior. La salida es una suma ponderada:

$$O(t) = \sum_{k=0}^{N-1} w_k\, S(t - k\Delta), \qquad w_0 = \alpha, \quad w_k = \frac{1-\alpha}{N-1}\ (k \ge 1), \quad \sum_k w_k = 1$$

- **Parámetros:** N (1–9 capas), Δ (1–10 fotogramas) y α, el «Peso actual», entre 0 y 1 (la barrita va de 0 a 100 %). Con N = 1 la salida es el fotograma actual ($w_0 = 1$).
- **Pesos iguales:** con α = 1/N todas las capas pesan lo mismo. El preset de referencia es N = 5, Δ = 2 y α = 0,2.
- **Memoria:** basta un búfer circular de $(N-1)\Delta + 1$ capas, como máximo 81 (`ParametrosEco::capacidadBuffer`).
- **Inicio del video:** mientras faltan capas, los pesos se renormalizan para que sigan sumando 1 y el fondo no se oscurezca (`ParametrosEco::pesos`).
- **Precisión:** la suma se hace en coma flotante con un único redondeo final (`EcoBocetoT<M>::procesar`).

### 7.2 Boceto de cada fotograma: cuatro filtros y el kernel propio

Cadena de `EcoBocetoT<M>::bocetar` (en `EcoBoceto.cpp`):

1. **Gris:** `cvtColor` de BGR a gris.
2. **CLAHE** (Ejemplo 5 de clase): mosaico de 8×8 y límite de recorte = valor/10. Iguala el contraste local, para que los trazos no dependan de la iluminación.
3. **Mediana:** ventana impar m (1 = apagada). Elimina el ruido impulsivo que el kernel de bordes convertiría en puntos sueltos.
4. **Bilateral:** diámetro d, $\sigma_s = d/3$ y $\sigma_c = 30$:
   $$w(p,q) = e^{-\lVert p-q\rVert^2/2\sigma_s^2}\, e^{-(I_p-I_q)^2/2\sigma_c^2}$$
   Suaviza las texturas (diferencias menores que ~30 niveles) y respeta los contornos fuertes.
5. **Kernel DoG propio** (sección 7.3), con `cv::filter2D` en coma flotante.
6. **Trazo por manipulación de píxeles** (sección 7.4).
7. **Dilatación** (Ejemplo 7 de clase): con un elemento elíptico de tamaño s ensancha el trazo (grosor del lápiz).
8. **Papel y color:**
   $$P = 255 - D_{\text{dil}}, \qquad B = c\,I + 255(1-c), \qquad S = \frac{B \odot P}{255}$$
   - P es el papel, con el trazo negro sobre blanco. Multiplicar oscurece como el grafito: P = 0 da negro y P = 255 deja la base.
   - c es el porcentaje de color de la escena bajo el trazo (0 = papel blanco).

Con el valor mínimo de su barrita, cada filtro queda desactivado. Así se puede mostrar su aporte en vivo.

### 7.3 Diseño del kernel DoG (filtro propio)

Para un tamaño impar k (3 a 31), se define (`ParametrosEco::kernelDoG`):

$$h = g\left(\frac{G_{\sigma_1}}{\sum G_{\sigma_1}} - \frac{G_{\sigma_2}}{\sum G_{\sigma_2}}\right), \qquad \sigma_2 = \frac{k-1}{6}, \qquad \sigma_1 = \frac{\sigma_2}{1{,}6}$$

- **Elección de $\sigma_2$:** su radio de 3σ coincide con el radio de la ventana, así que la gaussiana ancha cabe casi completa: 99,7 % de su masa en cada eje (99,5 % en la ventana cuadrada). Cada gaussiana se normaliza por su suma discreta.
- **Razón de 1,6:** con ella, la DoG aproxima al laplaciano de la gaussiana [2]. El kernel es un filtro pasa banda que responde a los bordes de escala ~σ.
- **Suma cero:** las dos gaussianas están normalizadas, así que $\sum h = 0$ salvo el redondeo de coma flotante. En una zona plana la respuesta es prácticamente nula (T21 comprueba $|\sum h| < 10^{-6}$ y $|E| < 10^{-3}$); con la rampa de la sección 7.4 eso da D < 0,05, que se redondea a 0: no aparecen trazos donde no hay bordes.
- **Signo de la respuesta:** $E = h_1 * I$, con $h_1$ el kernel con g = 1, es negativa en el lado oscuro de cada borde. Ahí se dibuja el trazo, como el sombreado de un lápiz.
- **Tamaño k:** controla la escala del borde y el costo. El costo depende del algoritmo que elige OpenCV 4.14 (comprobado en su código fuente, `modules/imgproc/src/filter.dispatch.cpp`, líneas 1244–1245):
  - **en OpenCL**, `filter2D` es una convolución directa, O(k²) por píxel: el núcleo OpenCL pasa de 0,97 a 1,48 ms de k = 11 a k = 31 a 640×480;
  - **en la CPU**, con entrada de 8 bits y salida `CV_32F`, OpenCV usa la DFT cuando el kernel tiene 50 coeficientes o más (k ≥ 9): de k = 11 a k = 31 la CPU sin IPP solo pasa de 9,56 a 10,79 ms. Por eso, en la CPU, la carga se satura sobre todo con el diámetro del bilateral (d = 25: 25,19 ms frente a 9,56 ms con d = 9, según `benchmark.md`).
- **Peso g (Etapa 5):** es el «peso del kernel» que pide la guía. La barrita «Peso DoG» vale g × 10, entre 1 y 50. Como la convolución es lineal, con $h = g\,h_1$ la respuesta es $h * I = g\,(h_1 * I) = g\,E$. El valor por defecto g = 1 reproduce exactamente el boceto anterior (T45: diferencia 0).

### 7.4 Trazo: umbral y rampa sobre la respuesta

$$D = \min\big(255,\ 50 \cdot \max(0,\ -gE - \tau)\big) = \min\big(255,\ 50g \cdot \max(0,\ -E - \tau/g)\big)$$

Lo implementan `convertTo` con escala −1 y desplazamiento −τ, `threshold` con `THRESH_TOZERO` y `convertTo` a 8 bits, que satura.

**Efecto del peso g:**

*Tabla 2. Efecto analítico del peso g sobre el trazo.*

| Qué cambia | Fórmula | Efecto en el trazo |
|---|---|---|
| Umbral efectivo | $-E > \tau/g$ | Con g mayor, bordes más débiles también dibujan |
| Pendiente | $50g$ niveles por unidad de respuesta | El trazo se oscurece más rápido |
| Saturación (negro) | $-E \ge (5{,}1 + \tau)/g$ | Con g = 1 y τ = 1 ocurre en $E \le -6{,}1$; con g = 2, en $E \le -3{,}05$ |
| Forma del kernel | No cambia | La escala del borde la fija k, no g |

**Resultado medido:**

*Tabla 3. Peso g en la prueba T45 (fotograma sintético de las pruebas; «tinta» = suma de los niveles del trazo D, en millones). Fuente: `resultados/salida_pruebas.txt`.*

| g | Píxeles de trazo | Tinta |
|---|---|---|
| 0,5 | 14 285 | 1,94 M |
| 1 | 16 431 | 3,13 M |
| 2 | 18 585 | 3,82 M |

La respuesta con g = 2 es exactamente el doble de la de g = 1.

![Kernel DoG de 11×11](../../figuras/resultados_etapa1_kernel_dog_k11.png)

*Figura 2. Coeficientes del kernel DoG propio con k = 11 y g = 1: positivos en el centro y negativos en el anillo; suman 0. Fuente: `resultados/etapa1_kernel_dog_k11.png`.*

![Aporte de cada filtro](../../figuras/resultados_etapa1_filtros_sin_con.png)

*Figura 3. Aporte de cada filtro. Filas: CLAHE, mediana, bilateral y morfología; columnas: entrada, trazo sin el filtro y trazo con el filtro. Fuente: `resultados/etapa1_filtros_sin_con.png`.*

![Original, referencia y boceto](../../figuras/resultados_etapa1_original_referencia_boceto_t100.png)

*Figura 4. Fotograma 100 de la escena sintética de demostración: original, preset de referencia (eco en color de 5 capas iguales, sin boceto) y eco con boceto. Fuente: `resultados/etapa1_original_referencia_boceto_t100.png`.*

![Trazo con tres pesos del kernel](../../figuras/etapa5_T45_trazo_peso_0.5_1.0_2.0.png)

*Figura 5. Trazo con g = 0,5, 1 y 2 sobre la misma entrada (prueba T45): con g mayor dibujan bordes más débiles y el trazo se oscurece. Fuente: `resultados/etapa5/T45_trazo_peso_0.5_1.0_2.0.png`.*

