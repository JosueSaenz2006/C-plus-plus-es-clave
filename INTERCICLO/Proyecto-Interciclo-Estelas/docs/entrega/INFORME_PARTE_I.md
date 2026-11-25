# Estelas temporales de bocetos con un kernel DoG propio: pipeline dual CPU/OpenCL, visualización 3D con VTK y aplicación Android nativa

**Proyecto Integrador, Parte I (interciclo): efectos visuales avanzados, multiplataforma y benchmarking OpenCL**
Visión Artificial · Carrera de Computación · Universidad Politécnica Salesiana, Cuenca · Docente: Ing. Vladimir Robles Bykbaev · Período octubre 2026 – febrero 2027

Autores: **[COMPLETAR: nombres del grupo]** · Grupo de proyecto: **[POR CONFIRMAR con el docente]** · Código: carpeta `Proyecto-Interciclo-Estelas/`, rama `feat/eco-boceto-camera-switch` (Etapa 6 en `feat/integrador-etapa6-cierre-parte1`)

> **Estado: versión final para la revisión del estudiante (Etapa 6, 21 de noviembre de 2026; actualización Android del 24 de noviembre de 2026).**
> - Todas las cifras vienen de ejecuciones guardadas en `resultados/`; cada tabla y figura indica su archivo de origen.
> - Las marcas **[COMPLETAR]** y **[POR CONFIRMAR]** las llena el estudiante (lista en `docs/entrega/REVISION_FINAL_PARTE_I.md`, sección 4).
> - **Actualización del 24 de noviembre de 2026:** ya hay resultados de un **teléfono Android físico**, un Samsung Galaxy A56, con la app Eco Boceto 1.2, 1.3 inicial y 1.3 final (secciones 8.4, 9.6 y 11). Van separados de los del **emulador** y de la **secuencia sintética**, que se conservan tal cual; ninguna cifra del emulador se presenta como del teléfono.
> - Las rutas de las figuras son relativas a este archivo.

---

## Resumen

Este trabajo presenta un efecto artístico propio para video en tiempo real. Cada fotograma se convierte en un **boceto a lápiz** y se combina con sus fotogramas anteriores para dejar una **estela temporal** del movimiento.

El boceto aplica cuatro filtros: CLAHE, mediana, bilateral y dilatación. Los bordes salen de un **kernel de diferencia de gaussianas (DoG) propio del proyecto**, que se aplica con `cv::filter2D` y tiene tamaño y peso ajustables en tiempo real. La estela es una suma ponderada de N capas separadas Δ fotogramas.

El mismo código C++ se compila dos veces, una con `cv::Mat` (CPU) y otra con `cv::UMat` (T-API de OpenCL). En un portátil con una RTX 3060, el pipeline OpenCL es entre **6,7× y 14,0× más rápido** que la CPU más rápida, con las transferencias incluidas, y su salida es equivalente (MAE de 0,010 a 0,019 niveles de 255 frente a la CPU sin IPP).

En el escritorio, el video procesado se muestra como **textura dinámica de un plano o de un prisma que gira** en `cv::viz` (VTK), con la proyección pinhole verificada a menos de 2,5 px. Con la NVIDIA dibujando por PRIME, la vista llega a 72 FPS de presentación (bucle completo, con vsync).

Una **aplicación Android nativa**, Eco Boceto, reutiliza el núcleo C++ por JNI. La versión estable obtuvo 31/31 pruebas instrumentadas en el emulador Android 16 y se probó en CPU en el Galaxy A56. Una compilación experimental habilitó OpenCL 3.0 en la Xclipse 540 y verificó 256/256 resultados de un kernel en la app. En ocho comparaciones pareadas, OpenCL aceleró el bilateral de diámetro 25 en ambas resoluciones, con un máximo de 2,36× a 1280×720. La CPU fue más rápida en los otros seis casos.

## Abstract

We present an original real-time video effect that turns each frame into a pencil sketch and blends it with previous frames to leave a temporal trail of the motion.

The sketch combines four filters (CLAHE, median, bilateral and dilation) with a custom difference-of-Gaussians (DoG) kernel applied through `cv::filter2D`; its size and weight can be changed at run time. The trail is a weighted sum of N layers spaced Δ frames apart.

The same C++ code is compiled for the CPU (`cv::Mat`) and for OpenCL through OpenCV's Transparent API (`cv::UMat`). On a laptop with an RTX 3060, the OpenCL pipeline is 6.7× to 14.0× faster than the fastest CPU configuration, transfers included, with equivalent output (MAE of 0.010 to 0.019 gray levels out of 255 against the CPU without IPP).

On the desktop, the processed video is mapped as a dynamic texture onto a plane or a rotating prism in `cv::viz` (VTK), with the pinhole projection verified within 2.5 px; with NVIDIA PRIME rendering, the full display loop reaches 72 FPS (vsync on).

A native Android app, Eco Boceto, reuses the C++ core through JNI. The stable build passed 31/31 instrumented emulator tests and ran on the CPU on a Samsung Galaxy A56. An experimental build enabled OpenCL 3.0 on its Xclipse 540 GPU and verified all 256 results of an in-app kernel. In eight paired comparisons, OpenCL sped up the diameter-25 bilateral workload at both resolutions, reaching 2.36× at 1280×720. The CPU was faster in the other six cases.

---

## 1. Introducción

La guía del proyecto [18] pide un efecto artístico de video en tiempo real, al estilo del videoclip *Take on Me* de a-ha, con estas condiciones:
- un **filtro propio**, distinto al de los demás grupos;
- al menos **cuatro filtros vistos en clase**;
- **dos implementaciones**: CPU con `cv::Mat` y GPU con la API transparente de OpenCL (`cv::UMat`);
- **controles para saturar la carga** y una **comparación medida de tiempos**;
- **visualización 3D con VTK** en el escritorio;
- una **aplicación móvil Android con C++ nativo y JNI**.

Nuestra propuesta combina dos ideas:
1. **Un boceto a lápiz por fotograma**, con bordes de un kernel DoG propio.
2. **Un eco temporal** de esos bocetos. Lo inspiró el efecto de copias translúcidas del video «Descubriendo mis habilidades» de Fernanfloo.

El resultado es una «estela de bocetos»: el sujeto en movimiento deja copias dibujadas cada vez más tenues. Es un pipeline artístico propio y no el *Sketch* básico de la figura 2 de la guía.

## 2. Problema

Un efecto así, a 30 FPS, enfrenta tres problemas:

1. **Costo computacional.** El boceto encadena filtros no lineales y una convolución de hasta 31×31. A 1280×720 con la carga máxima (k = 31, d = 25), la CPU más rápida tarda 62,5 ms por fotograma y OpenCV con IPP, 392,8 ms (tabla 5): los dos quedan lejos de los 33,3 ms que permite una cámara de 30 FPS.
2. **Portabilidad.** El mismo algoritmo debe correr en un PC con GPU discreta y en un teléfono con una GPU integrada que quizá ni siquiera expone OpenCL. Además, no hay que escribirlo dos veces.
3. **Medición honesta.** Para decir que la GPU acelera, hay que medir con condiciones comparables:
   - esperar a que terminen los kernels asíncronos;
   - separar las transferencias;
   - descartar el calentamiento;
   - comprobar que la GPU realmente trabaja.

## 3. Objetivos

**General.** Diseñar e implementar un efecto artístico propio de video en tiempo real con pipeline dual CPU/OpenCL, visualizado en 3D con VTK en el escritorio y portado a Android con JNI. El rendimiento se mide de forma reproducible.

**Específicos.**
1. Diseñar y justificar matemáticamente un kernel DoG propio, y combinarlo con CLAHE, mediana, bilateral y morfología.
2. Implementar el efecto una sola vez para `cv::Mat` y `cv::UMat`, con salida equivalente.
3. Medir tiempos (subida, núcleo y bajada), FPS, memoria y uso de la GPU, y permitir saturar la carga en vivo.
4. Proyectar el video procesado como textura dinámica sobre primitivas 3D en `cv::viz`, verificando la proyección pinhole.
5. Construir una app Android que use el mismo núcleo C++ por JNI y que detecte OpenCL sin suponerlo.
6. Validarlo todo con pruebas automáticas y documentar las limitaciones.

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

## 5. Arquitectura de la solución

![Arquitectura de la solución](../../resultados/etapa6/fig01_arquitectura.png)

*Figura 1. Arquitectura de la solución: el núcleo `EcoBoceto.cpp` es el mismo archivo en el escritorio y en Android. Fuente: elaboración propia (asistida por IA) a partir del código; se regenera con `docs/diagrama_arquitectura.py`.*

*Tabla 1. Capas del software.*

| Capa | Archivos | Función |
|---|---|---|
| Núcleo del efecto | `EcoBoceto.hpp/.cpp` | Parámetros, kernel DoG, boceto y eco; plantilla `EcoBocetoT<M>` con M = `Mat` o `UMat` |
| Medición | `Rendimiento.hpp/.cpp` | Tiempos con `std::chrono` y `ocl::finish()`; estadística; equivalencia CPU/OpenCL; RAM/VRAM; benchmark |
| Vista 3D | `Vista3D.hpp/.cpp` | Geometría (caras, poses, pinhole, texturas) y ventana `cv::viz` |
| App de escritorio | `Principal.cpp` | Captura, barritas, teclas, métricas en pantalla, exportación |
| App Android | `android/app/src/main/cpp/` (`ProcesadorAndroid`, `native-lib.cpp`) y `android/app/src/main/java/...` (`MainActivity`, `Procesador`, `VistaCamara`) | Puente JNI, cámara, interfaz y métricas |
| Pruebas | `tests/Pruebas.cpp` (45/45) y `android/app/src/androidTest/` (31/31) | Verificación automática |

## 6. Metodología

El trabajo se hizo en etapas, cada una revisada antes de la siguiente:
1. **Etapa 1:** el efecto.
2. **Etapa 2:** el pipeline dual y el benchmark.
3. **Etapa 3:** VTK.
4. **Etapa 4:** Android.
5. **Etapa 5:** cierre y mejoras.
6. **Etapa 6:** control de calidad y paquete de entrega.

Cada etapa dejó pruebas automáticas y un documento técnico (`docs/ETAPA*.md`).

**Entorno de medición:**
- **Equipo:** Intel i7-11370H (4 núcleos y 8 hilos); NVIDIA RTX 3060 Laptop de 6 GB con driver 620.70.06, OpenCL 3.0 y enlace PCIe 4.0 ×4; Intel Iris Xe; pantalla de 1920×1080 a 144 Hz.
- **Software:** CachyOS; OpenCV 4.14 compilado con OpenCL, IPP, TBB y VTK 9.7.1. También se probó con OpenCV 5.0.
- **Android:** NDK 30, AGP 9.5.2 y OpenCV Android SDK 4.14. Emulador de Android 16 x86_64, sin OpenCL. Teléfono Samsung Galaxy A56 (SM-A566E): Android 17 (SDK 37), arm64-v8a, Exynos 1580 con GPU Xclipse 540, conectado por depuración USB el 24 de noviembre de 2026.

**Protocolo de benchmark:**
- **Mismas entradas:** los tres pipelines (CPU con IPP, CPU sin IPP y OpenCL) reciben los mismos fotogramas, cargados antes en RAM, y los mismos parámetros.
- **Calentamiento fuera de la medición:** max(30 fotogramas, capacidad del búfer, 1 s).
- **Tiempos:** con `std::chrono`, cerrando cada parte OpenCL con `cv::ocl::finish()`. Se reportan la mediana, el p95 y la media.
- **Speedup:** se calcula con medianas contra la CPU más rápida, para no inflarlo.
- **Dos FPS distintos:** el *FPS de procesamiento* mide solo el pipeline (en la tabla 5, 1000 / media del tiempo total, como en `benchmark.md`); el *FPS de presentación* mide el bucle completo de la app: captura, proceso, vista y espera de la pantalla. No se comparan entre sí.
- **Repetición:** el barrido se repitió dos veces. La mayor diferencia entre corridas fue de 4,7 % en OpenCL y 3,6 % en CPU sin IPP.

**Verificación:**
- pruebas con fotogramas sintéticos y resultados esperados conocidos;
- ASan + UBSan;
- compilación con dos versiones de OpenCV;
- mediciones en la pantalla real, pruebas instrumentadas en Android (emulador) y mediciones de la app en un teléfono físico.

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

![Kernel DoG de 11×11](../../resultados/etapa1_kernel_dog_k11.png)

*Figura 2. Coeficientes del kernel DoG propio con k = 11 y g = 1: positivos en el centro y negativos en el anillo; suman 0. Fuente: `resultados/etapa1_kernel_dog_k11.png`.*

![Aporte de cada filtro](../../resultados/etapa1_filtros_sin_con.png)

*Figura 3. Aporte de cada filtro. Filas: CLAHE, mediana, bilateral y morfología; columnas: entrada, trazo sin el filtro y trazo con el filtro. Fuente: `resultados/etapa1_filtros_sin_con.png`.*

![Original, referencia y boceto](../../resultados/etapa1_original_referencia_boceto_t100.png)

*Figura 4. Fotograma 100 de la escena sintética de demostración: original, preset de referencia (eco en color de 5 capas iguales, sin boceto) y eco con boceto. Fuente: `resultados/etapa1_original_referencia_boceto_t100.png`.*

![Trazo con tres pesos del kernel](../../resultados/etapa5/T45_trazo_peso_0.5_1.0_2.0.png)

*Figura 5. Trazo con g = 0,5, 1 y 2 sobre la misma entrada (prueba T45): con g mayor dibujan bordes más débiles y el trazo se oscurece. Fuente: `resultados/etapa5/T45_trazo_peso_0.5_1.0_2.0.png`.*

## 8. Implementación

### 8.1 Una sola implementación para `cv::Mat` y `cv::UMat`

El efecto es la plantilla `EcoBocetoT<M>` (en `EcoBoceto.hpp`), compilada como `EcoBoceto = EcoBocetoT<Mat>` y `EcoBocetoOCL = EcoBocetoT<UMat>`. Las diferencias:

*Tabla 4. `cv::Mat` frente a `cv::UMat` en este pipeline.*

| | `cv::Mat` (CPU) | `cv::UMat` (T-API) |
|---|---|---|
| Memoria | RAM del proceso | Búfer OpenCL. En una GPU discreta es VRAM; se sube y se baja con `copyTo` |
| Ejecución | Síncrona: al volver, la función terminó | Asíncrona: la función **encola** un kernel y vuelve. Hay que esperar con `cv::ocl::finish()` antes de leer el reloj |
| Paralelismo | IPP y TBB en los núcleos de la CPU | Miles de hilos de la GPU |
| Sin versión OpenCL de una función o sin dispositivo | — | La T-API ejecuta la versión de CPU sobre el `UMat` (fallback) |

**Medición (Etapa 2):**
- **Tiempos por partes:** subida (RAM → VRAM), núcleo (`procesar` + `finish`) y bajada (VRAM → RAM), en `Rendimiento.cpp::medir`.
- **Activación de OpenCL:** solo cuando se elige.
- **Descripción del dispositivo:** `describirOpenCL()` informa el dispositivo real (nombre, versión, driver, unidades de cómputo).
- **Fallback conocido:** si la mediana pasa de 5, la app avisa que esa etapa corre en la CPU, porque OpenCV 4.14 solo trae mediana OpenCL para ventanas 3 y 5.

### 8.2 Controles y métricas en el escritorio

**Barritas de la ventana `Controles`:**
- `OpenCL` (pipeline) e `IPP`;
- `Efecto`, `Boceto`, `Capas`, `Separacion` y `Peso actual`;
- `CLAHE`, `Mediana`, `Bilateral` y `Morfologia`;
- **`Kernel DoG` (k = 3–31)** y **`Peso DoG` (g × 10)**;
- `Trazo` (τ) y `Color`.

**Saturar la carga en vivo:** se suben `Kernel DoG` y `Bilateral`. La pantalla muestra:
- los ms del pipeline activo (en OpenCL, subida + núcleo + bajada);
- la RAM;
- la CPU del proceso, como % del total de sus 8 hilos lógicos;
- la GPU (% de uso, estado de energía y VRAM del proceso, con `nvidia-smi`).

**Tecla `b`:** compara en vivo CPU con IPP, CPU sin IPP y OpenCL sobre los últimos 10 fotogramas.

**Benchmark reproducible:** `vision.bin <video> --benchmark <carpeta>` mide 23 configuraciones × 3 pipelines y escribe CSV y Markdown.

### 8.3 Integración espacial 3D con VTK (`cv::viz`)

- **Objetos:**
  - un **plano** `viz::WImage3D`, cuya textura se actualiza con `setImage` en cada fotograma;
  - un **prisma** de seis caras `viz::WMesh`, con coordenadas de textura (s, t) por vértice y 12 triángulos. Gira alrededor de su eje vertical a ω grados/s ($\theta \mathrel{+}= \omega\,\Delta t$, independiente de los FPS).
- **Transformaciones afines:** cada cara tiene una pose $[R \mid t]$ (`cv::Affine3d`) respecto del objeto, y el objeto gira con $R_y(\theta)$. La cámara usa la convención de OpenCV (y hacia abajo).
- **Proyección pinhole:** con un ángulo de visión vertical de 30°,
  $$f = \frac{H/2}{\tan 15^\circ}, \qquad s\,[u, v, 1]^T = K\,[R \mid t]\,[X, Y, Z, 1]^T$$
  - Para la ventana de 1280×720, f = 1343,5 px.
  - Cada cara plana se proyecta con una homografía $H = K\,[r_1\ r_2\ t']\,A$.
- **Mapeo de texturas:** el píxel (u, v) va a $s = (u + \tfrac12)/W$ y $t = (v + \tfrac12)/H$. La GPU interpola (s/Z, t/Z, 1/Z) con corrección de perspectiva.
- **Verificación (T33 y T37):** se proyectan las esquinas del plano con K y la pose que informa VTK y se buscan en el render real. El error es de 1,81 px de frente, 2,45 px con el objeto girado 35° y 1,94 px con la cámara oblicua.
- **Recorte al girar:** un volumen invisible que encierra lo que barre el objeto evita que los planos de recorte corten el plano o el prisma.

![VTK en la pantalla real](../../resultados/etapa3/captura_pantalla_prisma_intel.png)

*Figura 6. Prisma texturizado con el video procesado en la ventana VTK real del portátil (1280×720, dibujando la Intel). Fuente: `resultados/etapa3/captura_pantalla_prisma_intel.png`.*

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

## 9. Resultados

### 9.1 Equivalencia CPU/OpenCL

- **T26:** 40 fotogramas a 640×480 con los parámetros de la app.
  - Solo eco: diferencia máxima ≤ 1, que es el redondeo final.
  - Con boceto: MAE ≤ 0,1 niveles, ≤ 0,1 % de valores con diferencia > 2 y PSNR ≥ 50 dB.
- **En el benchmark** (21 configuraciones con boceto): MAE de 0,0097 a 0,0189 y PSNR de 59,4 a 67,7 dB frente a la CPU sin IPP. Frente a la CPU con IPP son iguales salvo con d = 5, donde el bilateral de IPP difiere (MAE 0,52 y 0,54; PSNR 46,8 y 46,5 dB). El eco solo es idéntico bit a bit.
- **Sin OpenCL:** la ruta `UMat` da diferencia exactamente 0 (T29). Esto muestra que las pequeñas diferencias con OpenCL vienen de los kernels de la GPU.

### 9.2 Tiempos y speedup (escritorio, RTX 3060)

*Tabla 5. Mediana de ms por fotograma, FPS de procesamiento y speedup contra la CPU más rápida (RTX 3060 Laptop e i7-11370H). Fotogramas seguidos, salvo la última fila. Fuente: [`resultados/etapa2/benchmark/benchmark.md`](../../resultados/etapa2/benchmark/benchmark.md).*

| Resolución | Configuración | CPU con IPP (ms) | CPU sin IPP (ms) | OpenCL: subida + núcleo + bajada (ms) | FPS de procesamiento (mejor CPU → OpenCL) | Speedup total |
|---|---|---|---|---|---|---|
| 640×480 | defecto (k = 11, d = 9) | 22,17 | 9,56 | 0,23 + 0,97 + 0,21 = **1,43** | 103 → 679 | **6,7×** |
| 640×480 | carga máxima (k = 31, d = 25) | 137,06 | 26,48 | **1,89** | 37 → 515 | **14,0×** |
| 1280×720 | defecto | 64,21 | 25,73 | 0,58 + 1,91 + 0,49 = **2,99** | 38 → 326 | **8,6×** |
| 1280×720 | carga máxima | 392,84 | 62,53 | **4,56** | 16 → 215 | **13,7×** |
| 1920×1080 | defecto | 71,08 | 58,90 | **6,22** | 17 → 159 | **9,5×** |
| 640×480 | mediana 7 (sin OpenCL) | 28,94 | 16,90 | 13,52 | 59 → 72 | 1,3× |
| 640×480 | defecto, a ritmo de cámara (30 FPS) | 21,36 | 8,98 | 8,83 | 111 → 110 | 1,0× |

FPS de procesamiento = 1000 / media del tiempo total (solo el pipeline). El speedup usa las medianas.

![FPS por resolución](../../resultados/etapa2/grafica_fps_por_resolucion.png)

*Figura 7. FPS de procesamiento por resolución con los parámetros por defecto (k = 11, d = 9) y fotogramas seguidos: mejor CPU frente a OpenCL. Fuente: `resultados/etapa2/benchmark/`, gráfica de `docs/graficas_etapa2.py`.*

![Saturación](../../resultados/etapa2/grafica_carga_kernel_bilateral.png)

*Figura 8. Saturación a 1280×720: mediana de ms por fotograma al subir k (kernel DoG) y d (bilateral), en CPU con y sin IPP y en OpenCL. Fuente: `resultados/etapa2/benchmark/benchmark.md`.*

### 9.3 Memoria en cada modo

*Tabla 6. Memoria por modo en procesos separados, con los 795 fotogramas de `vtest.avi` (768×576). FPS del pipeline = 1000 / mediana; RAM pico = VmHWM; VRAM según `nvidia-smi`. Fuente: [`resultados/etapa2/app_cpu_vs_opencl.txt`](../../resultados/etapa2/app_cpu_vs_opencl.txt).*

| Modo | ms por fotograma | FPS del pipeline | RAM pico | VRAM del proceso |
|---|---|---|---|---|
| CPU (IPP) | 32,02 | 31,2 | 104,1 MB | 0 MB |
| CPU sin IPP | 13,86 | 72,2 | 103,5 MB | 0 MB |
| OpenCL | 1,92 | 520,7 | 272,3 MB | 146 MB (112 MB son del contexto) |
| `UMat` sin dispositivo | 32,96 | 30,3 | 135,8 MB | 0 MB |

**Lectura, sin extrapolar:** el modo OpenCL usa 168 MB más de RAM pico que la CPU (272,3 frente a 104,1 MB). El benchmark mide que solo activar OpenCL (runtime, contexto y cola) sube la RAM del proceso de 127,3 a 321,5 MB antes de procesar un fotograma: el aumento viene de inicializar OpenCL y no de las imágenes; no se midió cómo se reparte dentro del driver. La VRAM del proceso es 146 MB, y 112 MB aparecen al crear el contexto. En Android no hay medida de memoria de la GPU por proceso (sección 11).

![Memoria por modo](../../resultados/etapa2/grafica_memoria_por_modo.png)

*Figura 9. RAM pico y VRAM del proceso (MB) en cada modo, en las condiciones de la tabla 6. Fuente: `resultados/etapa2/app_cpu_vs_opencl.txt`.*

### 9.4 Evidencia de ejecución en la GPU

- **Dispositivo:** el que informa OpenCV es la RTX 3060, y `clinfo` muestra una sola plataforma.
- **Memoria en la GPU:** `nvidia-smi` lista al proceso con 146 MB solo en modo OpenCL.
- **Uso de la GPU:** promedio de 53,4 % durante la medición OpenCL, contra 0,3 % y 0,0 % en CPU.
- **Kernels compilados:** la caché de OpenCV tiene un programa por cada función del pipeline.
- **Perfil por etapa** (1280×720, valores por defecto): el bilateral tarda 0,28 ms en OpenCL y 4,38 ms en la CPU sin IPP; el DoG, 0,16 frente a 12,05 ms.
- **Salida:** difiere mínimamente de la CPU, mientras que la ruta `UMat` sin OpenCL da diferencia 0.

![Uso de la GPU](../../resultados/etapa2/grafica_uso_gpu_benchmark.png)

*Figura 10. Uso de la GPU (%) según `nvidia-smi` a lo largo del benchmark completo, por tramos de CPU y de OpenCL. Fuente: `resultados/etapa2/nvidia_smi_monitor.csv`.*

### 9.5 VTK, Optimus y PRIME

*Tabla 7. Pantalla real con los primeros 150 fotogramas de `vtest.avi` (768×576) y ventana VTK de 1280×720. Proceso = mediana del pipeline; FPS de presentación = FPS reales del bucle completo que informa la app. Fuente: [`resultados/etapa3/app_pantalla.txt`](../../resultados/etapa3/app_pantalla.txt).*

| Configuración | Pipeline | Proceso (ms) | Bucle completo (ms) → FPS de presentación |
|---|---|---|---|
| Sin ventanas | CPU | 32,99 | 34,94 → 28,6 |
| Sin ventanas | OpenCL | 2,14 | 3,83 → 261,4 |
| VTK plano, dibuja la Intel (por defecto) | CPU | 33,11 | 55,71 → 18,0 |
| VTK plano, dibuja la Intel (por defecto) | OpenCL | **13,26** | 39,23 → 25,5 |
| VTK plano, dibuja la NVIDIA (PRIME) | OpenCL | **2,54** | 13,90 → **71,9** |
| VTK plano, PRIME sin vsync | OpenCL | 2,42 | 8,46 → 118,2 |

**Por qué cambia tanto según quién dibuja:**
- **Optimus por defecto:** en este portátil la ventana VTK (OpenGL) la dibuja la **Intel integrada**. La NVIDIA solo recibe ráfagas de trabajo OpenCL, el driver la baja a estados de energía P5 o P8 con PCIe gen1 o gen2, y el pipeline OpenCL pasa de 2,1 a 13 ms. Es el mismo efecto que se mide a ritmo de cámara.
- **Con PRIME** (`__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`), la NVIDIA procesa y dibuja, se mantiene en P0 y la vista llega a 72 FPS con vsync.
- **Costo de la escena 3D:** la copia a la textura cuesta 0,55–0,8 ms por fotograma.

![Latencia con y sin VTK](../../resultados/etapa3/grafica_latencia_con_y_sin_vtk.png)

*Figura 11. Latencia del bucle completo (mediana, ms) y FPS de presentación con y sin VTK, en la pantalla real y en las condiciones de la tabla 7. Fuente: `resultados/etapa3/app_pantalla.txt`.*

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

![App Android en el emulador](../../resultados/etapa4/emulador/03_etapas.png)

*Figura 12. **EMULADOR** (Android 16 x86_64, sin OpenCL, cámara virtual): vista «Etapas» con los 9 pasos del boceto. No es una captura de un teléfono. Fuente: `resultados/etapa4/emulador/03_etapas.png`.*

![Registro de la app en el emulador](../../resultados/etapa5/emulador/grafica_registro_cpu_emulador.png)

*Figura 13. **EMULADOR**: FPS en pantalla, ms por fotograma (nativo y extremo a extremo), estado térmico y % de CPU del proceso durante los 155 s del registro de la app 1.1-etapa5; la tabla 8 descarta los 3 primeros segundos. Fuente: `resultados/etapa5/emulador/registro_20261121_165730.csv`, gráfica de `docs/graficas_etapa4.py`.*

**Teléfono físico: Samsung Galaxy A56.**
- **Equipo:** SM-A566E con Android 17 (SDK 37), arm64-v8a, Exynos 1580 y GPU Xclipse 540.
- **Cómo se probó:** el 24 de noviembre de 2026, por depuración USB, instalando solo Eco Boceto. El permiso de cámara lo dio el estudiante. Se registraron tres sesiones distintas (Eco Boceto 1.2 en vertical, Eco Boceto 1.3 inicial en vertical y Eco Boceto 1.3 final en horizontal), detalladas en [`telefono_fisico/README.md`](../../resultados/app_eco_boceto/telefono_fisico/README.md) y [`telefono_fisico_1.3/README.md`](../../resultados/app_eco_boceto/telefono_fisico_1.3/README.md).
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

### 9.7 Pruebas automatizadas

*Tabla 9. Pruebas automatizadas. En la Etapa 6 se repitieron las de escritorio con OpenCV 4.14 (compilación limpia en la nueva ruta del proyecto: 45/45, sin avisos) y las 11 instrumentadas; OpenCV 5.0 y ASan son de la Etapa 5.*

| Conjunto | Resultado |
|---|---|
| Escritorio, OpenCV 4.14 | **45/45** (siluetas, eco y boceto, dual CPU/OpenCL, VTK fuera de pantalla, capa nativa de Android y peso del kernel), sin avisos de compilación |
| Escritorio, OpenCV 5.0 | **45/45** |
| ASan + UBSan | Sin errores en las pruebas del núcleo y de la capa nativa (T21–T25, T40–T45) |
| Android, emulador (Etapas 5–6) | **11/11** instrumentadas: JNI, parámetros, historial, errores, fallback sin OpenCL, peso del kernel, % de CPU y ciclo de vida (pausa, giro, recreación y cierre) |
| Android, emulador, interfaz Eco Boceto 1.2 (24 nov 2026) | **22/22** al cierre de calidad (tras **17/17** en la primera versión): las 11 anteriores, 10 de la interfaz (preset, selector, estelas, ↺, panel avanzado, Atrás, EN DIRECTO, backend real sin OpenCL, ayuda, permiso, pausa, giro y recreación) y 1 de movimiento con una secuencia sintética (estela de 0, 117 y 245 px con 1, 5 y 9 capas) |
| Android, emulador con cámara trasera y frontal, Eco Boceto 1.3 (24 nov 2026) | **31/31** en la versión final (`ProcesadorTest` 9, `CicloDeVidaTest` 2, `InterfazTest` 11, `EfectoEnMovimientoTest` 1 y `CambioDeCamaraTest` 8; evidencia en `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml`), tras **27/27** en la 1.3 inicial. En la primera ejecución de la 1.3 final se obtuvo **30/31** por una condición de carrera de la prueba del botón Atrás mientras se cerraba la ayuda; tras esperar a que la actividad recupere el foco, la segunda ejecución obtuvo **31/31** |
| Escritorio, regresión separada del cierre experimental (OpenCV 4.14) | **45/45** en una compilación nueva del proyecto experimental. [CTest](../../resultados/app_eco_boceto/opencl_android_experimental/regresion_escritorio_experimental.txt) |
| Galaxy A56, variante experimental inicial | **13/13** físicas: JNI y movimiento (10), kernel/benchmark, fallback y cámaras. [Diagnóstico y evidencia](../DIAGNOSTICO_OPENCL_GALAXY_A56.md) |
| Galaxy A56, variante experimental de cierre | **22/22** físicas: 21 regresiones pendientes de interfaz, ciclo de vida y cambio de cámara, más la repetición de la prueba experimental con ambas cámaras. [Instrumentación](../../resultados/app_eco_boceto/opencl_android_experimental/regresion_android_cierre.txt) |

Los conteos de la versión estable y de la variante experimental corresponden a compilaciones y entornos distintos. La prueba experimental de cámaras se repitió en el cierre.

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

[Diagnóstico y reproducción](../DIAGNOSTICO_OPENCL_GALAXY_A56.md) · [Kernel OpenCL](../../resultados/app_eco_boceto/opencl_android_experimental/prueba_kernel_opencv.txt) · [CSV con los ocho pares](../../resultados/app_eco_boceto/opencl_android_experimental/benchmark_sintetico.csv) · [FPS de cámara](../../resultados/app_eco_boceto/opencl_android_experimental/camaras_directo.txt)

## 10. Discusión

1. **La CPU de referencia importa.** El bilateral de IPP usa un solo hilo hasta 720p: la CPU «por defecto» es más lenta que sin IPP. Comparar contra ella inflaría el speedup (hasta 86×). Por eso se reporta contra la más rápida.
2. **Las transferencias limitan el speedup.** A 720p, subir y bajar cuesta 1,07 de 2,99 ms. Con un razonamiento tipo Amdahl (las transferencias no se aceleran), contra la CPU sin IPP el speedup no podría pasar de ~24× aunque el núcleo fuera instantáneo.
3. **La GPU necesita carga sostenida.** Con 30 FPS, entre fotogramas la GPU se queda ociosa y baja de energía: OpenCL ≈ CPU. Con fotogramas seguidos se mantiene en P0. La demostración debe hacerse con la NVIDIA dibujando (PRIME).
4. **Fallbacks:** la mediana con ventana 7 cae a CPU en OpenCV 4.14 incluso cuando UMat tiene OpenCL activo. CLAHE, bilateral, DoG y morfología tienen condiciones de despacho. La comparación móvil mide la ruta de procesamiento completa, incluidas transferencias y fallbacks. El kernel explícito confirma una ejecución en GPU.
5. **Escritorio frente a móvil** (características generales de cada plataforma, no mediciones):

   *Tabla 10. Escritorio frente a móvil.*

   | | Escritorio | Móvil |
   |---|---|---|
   | GPU y memoria | Discreta, con VRAM propia y PCIe | Integrada, con memoria compartida |
   | Runtime OpenCL | Presente en este equipo (driver NVIDIA) | Opcional, depende del fabricante; desde Android 12 hay que declararlo |
   | Calor | Ventiladores | Estrangulamiento térmico sin ventilador |

   La Xclipse 540 informó 4096 MB de memoria global por OpenCL. En la GPU integrada con memoria compartida, esa cifra no demuestra VRAM dedicada ni consumo por proceso.

## 11. Limitaciones

- **Un solo teléfono.**
  - La validación móvil se limita al Galaxy A56. En la variante experimental, CPU es la opción inicial y OpenCL se selecciona manualmente.
  - Android informó estado térmico máximo «leve» en la sesión 1.2, «ninguno» en las sesiones 1.3 inicial y final y «ninguno» antes y después de los ocho pares del experimento. Falta caracterizar sesiones prolongadas con OpenCL.
  - Las 31 pruebas históricas de la 1.3 corresponden al emulador. La variante experimental tiene instrumentación propia en el Galaxy A56 (§9.7).
  - La cámara frontal da menos FPS que la trasera en la sesión vertical (23,8 frente a 29,4); la causa no está medida, y las sesiones del teléfono con distinta orientación, iluminación o escena no se comparan entre sí como equivalentes.
  - El espejo de la frontal, las estelas con las dos cámaras, las dos orientaciones y el ícono de ajustes los verificó el estudiante a simple vista en la 1.3 previa a las últimas correcciones, sin grabación ni capturas de su imagen; en el APK 1.3 final se verificó la barra horizontal en el teléfono y ambas orientaciones en el emulador, quedando pendiente su inspección visual vertical en el A56.
  - La validación histórica de recuperación simuló una avería en el emulador. Los cambios manuales de la 1.3 estable en el teléfono no provocaron recuperaciones falsas.
  - El camino con OpenCL de la capa nativa está validado en el escritorio (T42).
- **Hoy el portátil no tiene cámara** (`/dev/video*` no existe). La demostración en vivo del escritorio necesita una webcam; mientras tanto se usan videos de archivo.
- **Medición de memoria en la GPU:** la VRAM por proceso se mide con `nvidia-smi` en el escritorio; en Android no hay medida por proceso sin root.
- **Latencia interna:** la extremo a extremo de Android es interna de la app; no incluye el sensor ni la composición de la pantalla.
- **Calidad visual:** se evaluó con escenas sintéticas, videos de prueba y las imágenes reales de la Etapa 1. En el teléfono, el estudiante vio el efecto en vivo con la cámara real, pero no se grabó: falta grabar una escena real con cámara.

## 12. Conclusiones

1. **El efecto propio cumple los requisitos de la guía.** Es un boceto con un kernel DoG justificado (suma cero, aproxima el LoG, tamaño y peso controlables), cuatro filtros de clase y manipulación de píxeles, más un eco temporal ponderado.
2. **La T-API permite una sola implementación** para CPU y GPU con salida equivalente. Con OpenCL en la RTX 3060, el pipeline completo es 6,7× a 14,0× más rápido que la mejor CPU, transferencias incluidas, y la ventaja crece con la carga.
3. **Los speedups dependen de las condiciones.** Las transferencias, los estados de energía de la GPU y la elección de la CPU de referencia cambian el speedup de 1,0× a 14×. Medir bien exige `ocl::finish()`, calentamiento y reportar las condiciones.
4. **La visualización 3D cumple el modelo geométrico.** VTK texturiza el video en tiempo real sobre un plano y un prisma, y la proyección pinhole coincide con el render a menos de 2,5 px. En este portátil con Optimus, dibujar con la NVIDIA (PRIME) fue decisivo: de 25 a 72 FPS de presentación.
5. **El mismo núcleo C++ corre en Android por JNI.** La variante experimental verificó OpenCL y aceleró el bilateral 25 a 640×480 y 1280×720. El preset fue más rápido en CPU en ambas resoluciones. CPU sigue como opción inicial.

## 13. Trabajo futuro

- Replicar el benchmark en otros dispositivos Android y caracterizar sesiones prolongadas.
- La Parte II del integrador (reconocimiento de ASL con firmas de forma y FFT) reutilizará la arquitectura Android/JNI.

## 14. Declaración de uso de inteligencia artificial

- **Herramienta:** se usó **Claude Code (Anthropic)**, un agente de programación con el modelo **Claude Opus 5.5**, en sesiones dirigidas por el estudiante durante las Etapas 1 a 6 (21 de noviembre de 2026) y en la app Eco Boceto 1.2 y 1.3 (24 de noviembre de 2026), y **Antigravity** para el cierre documental de la 1.3. El trabajo de interciclo (modo siluetas, 5 de noviembre) también tuvo asistencia de IA. Su conversación está respaldada en `INTERCICLO/RESPALDO-CHAT-2026-11-05/`, fuera de git por contener datos personales. **[COMPLETAR: otras herramientas usadas por el estudiante, por ejemplo para resumir el material del curso]**
- **Qué recibió asistencia:** prácticamente todo el código C++ y Java, los archivos CMake y Gradle, las pruebas automáticas, los scripts de gráficas y la documentación técnica. También la redacción de este informe, la búsqueda y verificación de las referencias, el guion y el storyboard del video, la página Web 2.0, la guía de demostración, el banco de preguntas y el simulacro de sustentación. La asistencia queda declarada en esta sección, en el anexo C y en `DECLARACION_USO_IA.md`. Los commits de cada etapa son:

  *Tabla 11. Commits de cada etapa.*

  | Etapa | Commit |
  |---|---|
  | 1 | `7d52b3e` |
  | 2 | `89326a3` |
  | 3 | `40d8008` |
  | 4 | `4ea4a13` |
  | 5 | `e846040` |
  | 6 | `29eef56` |
  | Producción del video y Web 2.0 | `649b0bb` |
  | App Eco Boceto 1.2 | `710e451` y `6891b12` |
  | Actualización documental de hashes e IA | `c1fec53` |
  | App Eco Boceto 1.3 (cambio de cámara) | `9287bc4` (`feat/eco-boceto-camera-switch`) |
- **Eco Boceto 1.3 (24 de noviembre de 2026): aportación propia asistida por IA.**
  - **Qué es:** el botón de cambio entre la cámara trasera y la frontal, con su ícono y el espejo de la frontal; la recuperación ante fallos de cámara; el ajuste de la barra superior para que el ícono de ajustes no quede cortado; y sus pruebas instrumentadas.
  - **En qué se apoya:** en el patrón del tutorial del docente [19] (`VISION-MATERIAL/MATERIAL DE CLASE/Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf`, título interno «Visión por computador en Android con OpenCV y OpenCL»: `JavaCameraView` con `CvCameraViewListener2`), que no incluye cambio de cámara, y en la interfaz de OpenCV 4.14 (`setCameraIndex`, `CAMERA_ID_FRONT` y `CAMERA_ID_BACK`). La carpeta completa de código del docente no estaba disponible.
  - No se añadieron dependencias ni código externo.
  - Los metadatos de los commits muestran solo al estudiante; aun así, esta asistencia de IA queda declarada aquí.
- **Cierre experimental:** Codex asistió en el diagnóstico, la compilación Android con OpenCL, la instrumentación y la documentación. El estudiante verificó y aprobó los resultados antes del cierre.
- **Qué se validó con pruebas:**
  - 45/45 pruebas de escritorio con OpenCV 4.14 y 5.0;
  - ASan + UBSan;
  - pruebas instrumentadas en Android, en el emulador: 11/11 hasta la Etapa 6, 17/17 y 22/22 en la 1.2, 27/27 en la 1.3 inicial y 31/31 en la 1.3 final, con cámara trasera y frontal;
  - dos corridas del benchmark;
  - mediciones en la pantalla real;
  - mediciones históricas en CPU (1.2, 1.3 inicial y 1.3 final), y mediciones CPU/OpenCL de la variante experimental (§9.8).

  Ninguna cifra de este informe sale de la IA sin una ejecución que la respalde. Las del teléfono salen de los registros y del benchmark de la propia app en el Galaxy A56. Las comprobaciones visuales del teléfono (espejo, estelas, orientación e ícono de ajustes en la 1.3 previa a las últimas correcciones) las hizo el estudiante a simple vista y se declaran como tales.
- **Aportes y decisiones del estudiante que constan en las sesiones:**
  - la idea del eco temporal, inspirada en el video de Fernanfloo (la referencia *Take on Me* es de la guía [18]);
  - las restricciones de trabajo: no inventar resultados, no modificar el código del docente, no actualizar drivers, CUDA ni OpenCV;
  - la aprobación de cada etapa tras revisar sus resultados;
  - la elección de herramientas (Android Studio, SDK y emulador) y la autorización de cada instalación;
  - la exigencia de separar escritorio, emulador y teléfono;
  - la prueba en el teléfono físico del 24 de noviembre de 2026: dio el permiso de cámara y verificó a simple vista el espejo de la frontal, las estelas con las dos cámaras, la orientación vertical y horizontal, y la visibilidad y funcionamiento del ícono de ajustes (en la 1.3 previa a las últimas correcciones).

  **[COMPLETAR por el estudiante: qué partes revisó línea por línea, qué ejecutó personalmente, qué modificó o rechazó.]**
- **Prompts:** el anexo C resume las instrucciones de cada etapa. Las transcripciones completas se guardan localmente y pueden entregarse al docente si las solicita.
- **Responsabilidad [POR CONFIRMAR por el estudiante]:** el estudiante declara que comprende la lógica matemática y el funcionamiento del código presentado, y que lo sustentará en la defensa oral. El banco de preguntas (`docs/entrega/BANCO_PREGUNTAS_SUSTENTACION.md`) y el simulacro (`docs/entrega/SIMULACRO_SUSTENTACION.md`) los redactó la herramienta de IA a partir del código; el estudiante los usa para prepararse.

## Referencias

Formato IEEE. Cada DOI se comprobó en Crossref y cada URL respondió el 21 de noviembre de 2026; el detalle está en `ENTREGA_PARTE_I/bibliografia/VERIFICACION_REFERENCIAS.md` y el BibTeX en `ENTREGA_PARTE_I/bibliografia/referencias.bib`.

[1] C. Tomasi and R. Manduchi, "Bilateral filtering for gray and color images," in *Proc. 6th Int. Conf. Computer Vision (ICCV)*, Bombay, India, 1998, pp. 839–846, doi: 10.1109/ICCV.1998.710815.

[2] D. Marr and E. Hildreth, "Theory of edge detection," *Proc. R. Soc. Lond. B*, vol. 207, no. 1167, pp. 187–217, 1980, doi: 10.1098/rspb.1980.0020.

[3] H. Winnemöller, J. E. Kyprianidis, and S. C. Olsen, "XDoG: An eXtended difference-of-Gaussians compendium including advanced image stylization," *Computers & Graphics*, vol. 36, no. 6, pp. 740–753, 2012, doi: 10.1016/j.cag.2012.03.004.

[4] J. E. Stone, D. Gohara, and G. Shi, "OpenCL: A parallel programming standard for heterogeneous computing systems," *Computing in Science & Engineering*, vol. 12, no. 3, pp. 66–73, 2010, doi: 10.1109/MCSE.2010.69.

[5] K. Pulli, A. Baksheev, K. Kornyakov, and V. Eruhimov, "Real-time computer vision with OpenCV," *Communications of the ACM*, vol. 55, no. 6, pp. 61–69, 2012, doi: 10.1145/2184319.2184337.

[6] R. Hartley and A. Zisserman, *Multiple View Geometry in Computer Vision*, 2nd ed. Cambridge University Press, 2004, doi: 10.1017/CBO9780511811685.

[7] R. Szeliski, *Computer Vision: Algorithms and Applications*, 2nd ed. Springer, 2022, doi: 10.1007/978-3-030-34372-9.

[8] S. M. Pizer et al., "Adaptive histogram equalization and its variations," *Computer Vision, Graphics, and Image Processing*, vol. 39, no. 3, pp. 355–368, 1987, doi: 10.1016/S0734-189X(87)80186-X.

[9] K. Zuiderveld, "Contrast limited adaptive histogram equalization," in *Graphics Gems IV*, P. S. Heckbert, Ed. Academic Press, 1994, pp. 474–485, doi: 10.1016/B978-0-12-336156-1.50061-6.

[10] T. Huang, G. Yang, and G. Tang, "A fast two-dimensional median filtering algorithm," *IEEE Trans. Acoustics, Speech, and Signal Processing*, vol. 27, no. 1, pp. 13–18, 1979, doi: 10.1109/TASSP.1979.1163188.

[11] R. M. Haralick, S. R. Sternberg, and X. Zhuang, "Image analysis using mathematical morphology," *IEEE Trans. Pattern Analysis and Machine Intelligence*, vol. PAMI-9, no. 4, pp. 532–550, 1987, doi: 10.1109/TPAMI.1987.4767941.

[12] M. D. Hanwell, K. M. Martin, A. Chaudhary, and L. S. Avila, "The Visualization Toolkit (VTK): Rewriting the rendering code for modern graphics cards," *SoftwareX*, vols. 1–2, pp. 9–12, 2015, doi: 10.1016/j.softx.2015.04.001.

[13] Khronos Group, "OpenCL: The open standard for parallel programming of heterogeneous systems." [Online]. Available: https://www.khronos.org/opencl/

[14] OpenCV, "OpenCL support" (core module documentation, 4.x). [Online]. Available: https://docs.opencv.org/4.x/dc/d83/group__core__opencl.html ; and "OpenCL – OpenCV." Available: https://opencv.org/opencl/

[15] OpenCV, "3D Visualizer" (viz module documentation, 4.x). [Online]. Available: https://docs.opencv.org/4.x/d1/d19/group__viz.html

[16] Android Developers, "JNI tips." [Online]. Available: https://developer.android.com/training/articles/perf-jni

[17] Android Developers, "`<uses-native-library>`." [Online]. Available: https://developer.android.com/guide/topics/manifest/uses-native-library-element

[18] V. Robles Bykbaev, "Formato de guía de proyecto integrador. Proyecto Integrador Final - Aceleración Multiplataforma (OpenCL/VTK) y Sistema Distribuido de Traducción de Lengua de Señas mediante Descriptores Morfológicos y Machine Learning," práctica 2-2, Visión Artificial, Carrera de Computación, Universidad Politécnica Salesiana, período octubre 2026 – febrero 2027.

[19] V. Robles Bykbaev (autor indicado como «vlarobbyk»), "Visión por computador en Android con OpenCV y OpenCL: guía práctica de desarrollo con C++ y Python," versión 1.1, material de la asignatura Visión Artificial, Universidad Politécnica Salesiana, 3 de octubre de 2026. Distribuido como `Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf`.

**Nota de uso:**
- las referencias [1] a [3] y [8] a [11] sustentan el diseño del efecto;
- [4], [13] y [14], la T-API y OpenCL; [5], OpenCV en tiempo real;
- [6], [7], [12] y [15], VTK y la geometría;
- [16], [17] y [19], Android;
- [18], los requisitos del proyecto.

## Anexo A. Reproducción

```bash
cmake -S . -B build && cmake --build build -j8 && (cd build && ctest)       # 45 pruebas
./build/vision.bin VIDEO --opencl                                             # app (VIDEO o índice de cámara)
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin VIDEO --opencl   # con la NVIDIA
./build/vision.bin VIDEO --benchmark resultados/etapa2/benchmark             # benchmark (~10 min)
cd android && ./gradlew assembleDebug connectedDebugAndroidTest   # JDK 17+; sdk.dir y opencv.dir en android/local.properties
```

## Anexo B. Documentos técnicos de respaldo

- `docs/FUNDAMENTO_TECNICO.md`: fórmulas y decisiones.
- `docs/ETAPA2_OPENCL.md`: método y tablas completas del benchmark.
- `docs/ETAPA3_VTK.md`: matemática 3D y FPS.
- `docs/ETAPA4_ANDROID.md`: arquitectura JNI y cumplimiento del tutorial.
- `docs/APP_ECO_BOCETO.md`: la app Eco Boceto (interfaz, cambio de cámara de la 1.3 y resultados del teléfono).
- `docs/PRUEBAS.md`: entorno, comandos y resultados.
- `docs/CORRESPONDENCIA_CLASE.md`: qué viene de los ejemplos de clase y qué es extensión.
- `docs/AUDITORIA_INTEGRADOR_COMPLETO.md`: control de requisitos.
- `docs/entrega/REVISION_FINAL_PARTE_I.md`: revisión final de la Etapa 6 y pendientes.
- `ENTREGA_PARTE_I/README.md`: paquete de entrega, generado con `docs/preparar_paquete_parte1.py`.

## Anexo C. Instrucciones (prompts) del estudiante por etapa

Resumen fiel de las instrucciones dadas a la herramienta de IA. Las transcripciones completas se conservan localmente.

*Tabla 12. Instrucciones principales del estudiante por etapa.*

| Fecha | Etapa | Instrucción principal del estudiante |
|---|---|---|
| 5 nov 2026 | Interciclo | Efecto de estelas en video con OpenCV y C++, sin resultados simulados y conservando los ejemplos del docente |
| 21 nov 2026 | Auditoría inicial | «No inventes pruebas, métricas, FPS ni resultados de GPU… Cuando autorice una etapa, explícame primero qué vas a realizar… No quiero que avances por múltiples fases sin mostrarme los resultados intermedios» |
| 21 nov 2026 | Etapa 1 | Eco temporal con boceto: kernel DoG propio y 4 filtros |
| 21 nov 2026 | Etapa 2 | Pipeline dual CPU/OpenCL y benchmarking riguroso; comparación justa; no modificar el código del profesor; no actualizar drivers, CUDA ni OpenCV |
| 21 nov 2026 | Etapa 3 | VTK: plano y prisma con textura dinámica, matemática de la proyección; «no confundas pruebas sintéticas… con una validación visual real» |
| 21 nov 2026 | Etapa 4 | App Android nativa con JNI que reutilice `EcoBoceto`; «no quiero… una recreación del algoritmo en Java/Kotlin»; «no inventes mediciones de un teléfono que todavía no se haya conectado» |
| 21 nov 2026 | Auditoría integral | Matriz de cumplimiento de la guía, análisis de la Parte II y plan de entrega |
| 21 nov 2026 | Etapa 5 | Tres mejoras pequeñas (CPU en Android, peso del kernel DoG, APK arm64), informe, Web 2.0, guion del video en inglés, guía de demostración y banco de preguntas |
| 21 nov 2026 | Etapa 6 | Control de calidad final: auditoría del informe y de las 19 referencias, paquete de entrega, Web 2.0, storyboard, simulacro y riesgos; «No declares verificado lo que no se ha probado físicamente» |
| 24 nov 2026 | Eco Boceto 1.2 y 1.3 | Rediseño de interfaz móvil, validación en Samsung Galaxy A56 por CPU sin suponer OpenCL, cambio entre cámara trasera y frontal con espejo y recuperación ante fallos, corrección de la barra superior y cierre documental del paquete sin inventar grabaciones ni exponer capturas privadas |
