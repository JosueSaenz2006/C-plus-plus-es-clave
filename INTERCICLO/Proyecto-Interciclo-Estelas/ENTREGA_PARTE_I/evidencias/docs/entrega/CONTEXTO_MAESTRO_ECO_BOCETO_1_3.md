# Contexto Maestro del Proyecto — Eco Boceto 1.3 (Parte I)

> **Propósito de este documento:** entregar a cualquier asistente de IA o revisor técnico un contexto **100 % autosuficiente** del proyecto **Eco Boceto 1.3** (Parte I del Proyecto Integrador de Visión por Computador, Universidad Politécnica Salesiana — UPS, Cuenca, Ecuador; docente: Ing. Vladimir Robles Bykbaev), sin depender de historiales previos de conversación.
>
> **Regla operativa vigente (CONGELACIÓN):** el código de producción de Eco Boceto 1.3 está **congelado**. No refactorizar, no añadir funcionalidades, no recompilar el APK validado, no inventar métricas y no mezclar la Parte I con la Parte II (ASL).

---

## 1. Objetivo original del proyecto

Diseñar e implementar un **efecto visual propio en tiempo real** para la asignatura de Visión por Computador: transformar cada fotograma de vídeo en un **boceto a lápiz** mediante un **kernel personalizado de Diferencia de Gaussianas (DoG)** combinado con cuatro filtros clásicos de clase, y componer los bocetos recientes en una **estela temporal que se desvanece** detrás de los objetos en movimiento (*Eco Boceto*).

El efecto nació a partir de un trabajo de interciclo centrado en estelas de siluetas (inspirado en un vídeo de referencia de *Fernanfloo*) y evolucionó para satisfacer todos los requisitos multiplataforma de la **Parte I** del Proyecto Integrador: ejecución dual **CPU (`cv::Mat`) vs. GPU OpenCL (`cv::UMat`, T-API)**, visualización espacial **3D con VTK (`cv::viz`)** en escritorio, y portabilidad a **Android nativo vía JNI** reutilizando el mismo núcleo C++17 sin reescribir el algoritmo en Java.

---

## 2. Requisitos de la guía oficial (Parte I)

**Fuente normativa:** `Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf` (Práctica 2-2, período octubre 2026 – febrero 2027, 15 páginas; entrega Parte I: **lunes 30 de noviembre de 2026, 23:59**).

- **Sistema — Parte I (15 puntos × Factor de Ponderación Individual $0{,}0\text{–}1{,}0$):**
  1. **Arquitectura Multiplataforma (20 % — 3,0 pts):** C++ con OpenCV, soporte OpenCL GPU en escritorio y móvil, y VTK (`cv::viz`) en escritorio.
  2. **Calidad y Diseño del Efecto (25 % — 3,75 pts):** al menos 4 filtros clásicos de clase + un filtro/kernel propio diseñado y aplicado con `cv::filter2D`, manipulación explícita de píxeles y justificación matemática.
  3. **Benchmark OpenCL T-API (25 % — 3,75 pts):** comparación rigurosa `cv::UMat` vs. `cv::Mat`, saturación en vivo, latencia/FPS en pantalla, memoria GPU/VRAM vs. CPU/RAM, controles interactivos en escritorio y móvil.
  4. **Integración Espacial 3D VTK (30 % — 4,5 pts; *baja a 15 % sin `cv::viz`*):** proyectar el vídeo procesado como textura dinámica en 3D con `cv::viz` en escritorio (sin usar `imshow` como ventana principal); en móvil mostrar vista original, efecto final y pasos intermedios.
- **Informe y Video-Blog — Parte I (*nota editorial en la guía: el título indica 5 puntos y el subtítulo indica Sobre 4 Puntos; confirmar con el docente*):**
  1. **Descripción detallada + publicación Web 2.0 (35 %).**
  2. **Resultados y gráficas en tiempo real (FPS y memoria GPU vs. CPU) + explicación matemática del filtro (25 %).**
  3. **Redacción, citas a artículos científicos y esquema de arquitectura (20 %).**
  4. **Video-blog en inglés con guion claro y conciso (20 %).**
- **Política de sustentación obligatoria:** $\text{Nota práctica} = (\text{Puntaje sobre 15}) \times F_{\text{individual}}$, con $F_{\text{individual}} \in [0{,}0,\ 1{,}0]$. Un dominio insuficiente en la defensa oral reduce directamente toda la nota técnica.

---

## 3. Evolución histórica (del Interciclo a Eco Boceto 1.3)

| Hito / Versión | Fecha | Commit (`git`) | Qué se construyó y validó |
|---|---|---|---|
| **Interciclo (modo siluetas)** | 05 nov 2026 | `15105a9` (base previa) | `GeneradorEstelas` (`Utilidades.hpp/.cpp`): sustracción contra fondo fijo, Canny + `distanceTransform`, `blendLinear`, desenfoque normalizado sin halos, 16 pruebas (`T01–T16`). |
| **Etapa 1 — Efecto propio Eco Boceto** | 21 nov 2026 | `7d52b3e` | `EcoBoceto`: kernel DoG propio (`k=3..31`), CLAHE, mediana, bilateral, dilatación, papel/trazo y eco temporal en `std::deque`. Pruebas `T17–T25`. |
| **Etapa 2 — Pipeline dual CPU/OpenCL y benchmark** | 21 nov 2026 | `89326a3` | Plantilla `EcoBocetoT<M>` (`Mat`/`UMat`), `Rendimiento.hpp/.cpp`, sincronización `cv::ocl::finish()`, `--benchmark` (23 configs × 3 pipelines), `nvidia-smi`. Pruebas `T26–T31`. |
| **Etapa 3 — Vista 3D con VTK (`cv::viz`)** | 21 nov 2026 | `40d8008` | `Vista3D.hpp/.cpp` con patrón PIMPL: plano (`WImage3D`) y prisma de 6 caras rotando (`WMesh`), verificación geométrica pinhole ($\le 2{,}45\text{ px}$), hallazgo Optimus/PRIME (`25,5 → 71,9 FPS`). Pruebas `T32–T39`. |
| **Etapa 4 — App Android nativa (JNI)** | 21 nov 2026 | `4ea4a13` | Proyecto Gradle `android/`, puente JNI `native-lib.cpp`, `ProcesadorAndroid.hpp/.cpp` reutilizando `EcoBoceto.cpp`, `JavaCameraView`, benchmark móvil y 11/11 pruebas instrumentadas en emulador Android 16. |
| **Etapa 5 — Cierre académico y entregables** | 21 nov 2026 | `e846040` | Peso continuo del kernel DoG $g \in [0{,}1,\ 5{,}0]$ (`T45`), pruebas `T40–T45` (45/45 totales en escritorio), informe, bibliografía verificada (19 citas IEEE), banco de preguntas y guía de demostración. |
| **Etapa 6 — Control de calidad y paquete autocontenido** | 21 nov 2026 | `29eef56` | Generador `docs/preparar_paquete_parte1.py` → `ENTREGA_PARTE_I/` con enlaces verificados y sanitización de rutas personales. |
| **Producción de video y Web 2.0** | 21 nov 2026 | `649b0bb` | `PRODUCCION_VIDEO/` (`escenas.json`, `construir_video.py`, `GRABACION.md`, `vtest_x8.mp4`) y `docs/web20_paginas.py` (`importar_notion.zip`). |
| **Eco Boceto 1.2 (UI limpia + validación Galaxy A56)** | 24 nov 2026 | `710e451`, `6891b12`, `c1fec53` | Interfaz enfocada en el efecto (selector Original/Eco Boceto, barra de estelas, distintivo `EN DIRECTO`, panel avanzado), 22/22 pruebas en emulador y validación física sostenida de 13,4 min + benchmark CPU en Samsung Galaxy A56. |
| **Eco Boceto 1.3 (cambio de cámara + resiliencia — CONGELADA)** | 24 nov 2026 | *Sin commit* sobre `c1fec53` (rama `feat/eco-boceto-camera-switch`) | Botón trasera ↔ frontal con espejo solo en frontal, reinicio seguro del historial, watchdog de recuperación (0,5 s / 8 s / 1 reintento), corrección del ícono de ajustes y chip adaptable, `OnBackInvokedDispatcher`, 31/31 pruebas en emulador y validación física en Galaxy A56. |

---

## 4. Decisiones técnicas clave

1. **Un solo código para CPU y GPU (`EcoBocetoT<M>`):** plantilla C++ en `EcoBoceto.hpp/.cpp` con instanciación explícita para `cv::Mat` (`EcoBoceto`) y `cv::UMat` (`EcoBocetoOCL`). Evita duplicar la lógica y permite comprobar equivalencia numérica etapa por etapa (`PSNR > 64 dB`, `MAE ≈ 0,018`).
2. **Baseline honesto de CPU (`OPENCV_IPP=disabled`):** en OpenCV 4.14 sobre Linux i7-11370H, Intel IPP ejecuta `bilateralFilter` en un solo hilo (`137 ms` en carga máxima), mientras que sin IPP OpenCV usa TBB multihilo (`26,48 ms`). Todas las relaciones de aceleración (*speedup*) del informe comparan OpenCL contra la **CPU más rápida** (sin IPP) para no inflar resultados.
3. **Sincronización explícita OpenCL:** toda llamada `cv::UMat` es asíncrona; `Rendimiento.cpp` llama a `cv::ocl::finish()` tras subida (`copyTo`), núcleo (`procesar`) y bajada (`copyTo`), midiendo cada fase por separado tras calentamiento previo.
4. **PIMPL en `Vista3D`:** aísla las cabeceras de `opencv2/viz.hpp` en `Vista3D.cpp` para que el resto del proyecto compile sin dependencias de VTK (especialmente Android, donde VTK no existe) y soporta compilación condicional `#ifdef TIENE_VIZ`.
5. **PRIME en portátil híbrido Intel + NVIDIA:** sin variables `PRIME`, OpenGL dibuja en la Intel iGPU y la RTX 3060 cae a estado `P5/P8` (25,5 FPS reales). Con `prime-run` (`__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`), la RTX 3060 permanece en `P0` y el bucle real con VTK alcanza **71,9 FPS** (118,2 FPS sin vsync).
6. **Puente JNI seguro (`native-lib.cpp`):** almacena `ProcesadorAndroid*` en un `jlong` gestionado con `std::unique_ptr`, envuelve cada llamada nativa en `protegido<R, F>` para convertir excepciones C++ en excepciones Java sin provocar `SIGABRT`, y reutiliza `EcoBoceto.cpp` directamente desde `android/app/src/main/cpp/CMakeLists.txt`.
7. **Resiliencia de cámara en Android 1.3 (`MainActivity.java`):** al cambiar trasera ↔ frontal se desactiva `JavaCameraView`, se reinicia el historial temporal nativo (`reiniciar()`) para no mezclar fotogramas de cámaras opuestas, se aplica espejo horizontal (`Core.flip(..., 1)`) solo en frontal, y un watchdog (`Handler`) verifica cada 0,5 s que lleguen fotogramas; si pasan 8 s sin señal, realiza un único intento automático con la otra cámara y muestra un aviso fijo si ninguna responde (cancelado limpiamente en `onPause`).
8. **Congelación del código (decisión Ponytail ULTRA):** tras la auditoría de simplicidad y con 76/76 pruebas aprobadas y APK validado en el teléfono físico, refactorizar añadiría riesgo sin aportar nota. El esfuerzo se concentra ahora en estudio, video-blog y defensa oral.

---

## 5. Arquitectura completa

```text
                       ┌─────────────────────────────────────────────┐
                       │    NÚCLEO COMPARTIDO C++17 (sin UI ni OS)   │
                       │  EcoBoceto.hpp / EcoBoceto.cpp              │
                       │  • EcoBocetoT<cv::Mat>   (CPU)              │
                       │  • EcoBocetoT<cv::UMat>  (OpenCL T-API)     │
                       │  • Kernel DoG propio + 4 filtros + eco      │
                       └──────────────┬───────────────┬──────────────┘
                                      │               │
             ┌────────────────────────┘               └────────────────────────┐
             ▼                                                                 ▼
┌─────────────────────────────────────────┐       ┌────────────────────────────────────────────┐
│        ESCRITORIO (Linux C++17)         │       │         ANDROID NATIVO (ARM64 / x86_64)    │
│ • Principal.cpp (CLI, bucle, trackbars) │       │ • MainActivity.java (UI, cámaras, watchdog)│
│ • Rendimiento.hpp/.cpp (benchmark,      │       │ • VistaCamara.java (subclase JavaCameraView)│
│   /proc/self/status, nvidia-smi async)  │       │ • Procesador.java (wrapper JNI sincronizado)│
│ • Vista3D.hpp/.cpp (PIMPL + cv::viz /   │       │ • native-lib.cpp (JNI jlong + protegido)   │
│   VTK: WImage3D plano y WMesh prisma)   │       │ • ProcesadorAndroid.hpp/.cpp (RGBA↔BGR,    │
│ • Utilidades.hpp/.cpp (modo siluetas)   │       │   vistas Original/Eco/Lado/Etapas, bench)  │
└─────────────────────────────────────────┘       └────────────────────────────────────────────┘
```

- **Flujo de un fotograma en escritorio:** `VideoCapture >> frame` → (opcional `copyTo` a `UMat`) → `EcoBocetoT<M>::procesar()` → (si `UMat`, `copyTo` a `Mat`) → textura en `Vista3D` (plano `WImage3D` o prisma `WMesh`) o ventana 2D `--2d` + ventana `Depuracion` (mosaico 2×3) y `Controles`.
- **Flujo de un fotograma en Android:** `JavaCameraView` entrega `RGBA` → `MainActivity.onCameraFrame()` (espejo solo si frontal) → `Procesador.procesar()` (`synchronized`) → JNI `native-lib.cpp` → `ProcesadorAndroid::procesar()` (`RGBA→BGR` → `EcoBoceto` → vista seleccionada `Original / Eco Boceto / Lado a lado / 9 Etapas` → `BGR→RGBA`) → pantalla Android.

---

## 6. Explicación matemática del efecto

Dado un fotograma de entrada $I_{\text{BGR}}(x,y)$ convertido a escala de grises $I_0 \in [0,255]$:

1. **CLAHE (filtro 1):** ecualización adaptativa por rejilla $8\times 8$ con límite de contraste $c \in [0,\ 4{,}0]$ (recorta cada histograma local antes de integrar la CDF para evitar amplificar ruido en zonas uniformes).
2. **Mediana (filtro 2):** ventana impar $m \in \{1, 3, 5, 7\}$; sustituye cada píxel por la mediana local, eliminando ruido impulsivo sin desplazar bordes.
3. **Filtro bilateral (filtro 3):** suaviza texturas preservando bordes fuertes ponderando por distancia espacial y diferencia fotométrica:
   $$I_B(\mathbf{p}) = \frac{1}{W_p}\sum_{\mathbf{q}\in\Omega_d(\mathbf{p})} I_M(\mathbf{q})\,\exp\!\left(-\frac{\|\mathbf{p}-\mathbf{q}\|^2}{2\sigma_s^2}\right)\exp\!\left(-\frac{(I_M(\mathbf{p})-I_M(\mathbf{q}))^2}{2\sigma_c^2}\right)$$
   con diámetro $d$ ajustable ($\sigma_c = 30$, $\sigma_s = 30$).
4. **Kernel DoG propio (filtro personalizado, aplicado con `cv::filter2D`):**
   $$G_\sigma(x,y) = \exp\!\left(-\frac{x^2+y^2}{2\sigma^2}\right), \qquad h_1(x,y) = \frac{G_{\sigma_1}(x,y)}{\sum G_{\sigma_1}} - \frac{G_{\sigma_2}(x,y)}{\sum G_{\sigma_2}}, \qquad h = g\,h_1$$
   con tamaño impar $k \in [3, 31]$, $\sigma_2 = \frac{k-1}{6}$ (regla $3\sigma$ en la ventana $k\times k$), $\sigma_1 = \frac{\sigma_2}{1{,}6}$ (razón de Marr–Hildreth que aproxima el Laplaciano de la Gaussiana, LoG) y peso continuo $g \in [0{,}1,\ 5{,}0]$.
   - **Propiedad de suma cero:** $\sum_{x,y} h(x,y) = 0 \implies$ cualquier región plana produce respuesta exactamente $0$ (sin trazos espurios).
   - **Linealidad:** $h \ast I_B = g\,(h_1 \ast I_B) = g\,E$, por lo que variar $g$ escala la sensibilidad del umbral efectivo a $\tau / g$.
5. **Extracción de trazo (manipulación de píxeles) y dilatación morfológica (filtro 4):**
   $$D(x,y) = \min\!\Big(255,\ 50\,\max\big(0,\ -g\,E(x,y) - \tau\big)\Big), \qquad D_{\text{dil}} = D \oplus B_{\text{elipse}}$$
   En el lado oscuro de un borde $E < 0 \Rightarrow -gE > \tau$ activa el trazo; la dilatación engrosa el trazo del lápiz antes de invertir.
6. **Papel y boceto del fotograma:**
   $$P = 255 - D_{\text{dil}} = \mathrm{NOT}(D_{\text{dil}}), \qquad S = \frac{B \odot P}{255}$$
   donde $B$ es blanco ($255$) o la base en color atenuado según el control `Color`.
7. **Estela temporal ponderada (búfer circular `std::deque`):**
   $$O(t) = \sum_{j=0}^{N-1} w_j\, S(t - j\,\Delta), \qquad w_0 = \alpha, \qquad w_j = \frac{1-\alpha}{N-1}\ (j \ge 1), \qquad \sum_{j=0}^{N-1} w_j = 1$$
   Al sumar los pesos exactamente $1$, un fondo estático conserva su luminosidad intacta, mientras los contornos en movimiento dejan $N-1$ copias pasadas separadas $\Delta$ fotogramas (capacidad máxima del búfer: $(N-1)\Delta + 1 \le 81$ fotogramas).
8. **Proyección pinhole en VTK (`Vista3D`):** cámara vertical $\text{FOV}_y = 30^\circ \Rightarrow f_y = f_x = \frac{H/2}{\tan(15^\circ)}$, centro de píxel $(u+0{,}5)/W$, proyección $s\,[u,v,1]^\top = \mathbf{K}[\mathbf{R}\mid\mathbf{t}][X,Y,Z,1]^\top$ verificada contra el render real en la prueba `T37` con error $\le 2{,}45\text{ px}$.

---

## 7. Correspondencia con los contenidos del docente

Resumen estricto contrastado contra los archivos reales de `VISION-MATERIAL` (detalle completo en `MANUAL_ESTUDIO_ECO_BOCETO_1_3.md` Parte A y `docs/CORRESPONDENCIA_CLASE.md`):

| Procedencia real | Elementos usados en Eco Boceto 1.3 |
|---|---|
| **Teoría de clase (`Unidad-1.pdf`, `Fundamentos-Conformación-Imágenes`, `26.10.15.clase.vision.txt`)** | Muestreo, cuantificación 8 bits ($b=M\times N\times k$), espacios de color BGR/gris, modelo de cámara estenopeica (*pinhole*). |
| **Ejemplos C++ del docente (`Ejemplo-0` a `Ejemplo-7`)** | Estructura `.hpp`/`.cpp`/`Principal.cpp` y ejecutable `vision.bin` (Ej. 0); `VideoCapture`, `flip`, `waitKey(23)`, ESC (Ej. 2, 3, 5); `createTrackbar`/`getTrackbarPos` (Ej. 3, 7); `createCLAHE` y `medianBlur` (Ej. 5); `GaussianBlur` y `addWeighted` (Ej. 6, 7); `Laplacian` como base conceptual de 2.ª derivada (Ej. 7); `getStructuringElement` + `morphologyEx` (Ej. 7); mosaicos con `copyTo(Rect)` (Ej. 5–7). |
| **Tutorial OpenCL/VTK/Android del docente (`Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf`)** | Compilación con OpenCV 4.14; uso de `cv::UMat`, `ocl::haveOpenCL`, `ocl::setUseOpenCL`, `ocl::Device`; comparación píxel a píxel CPU vs. OpenCL; `cv::viz::Viz3d`, `WCoordinateSystem`, `WText`, `WMesh`; patrón Android `JavaCameraView` + `CvCameraViewListener2` + JNI + `CMakeLists.txt`. |
| **Extensiones propias del proyecto (pedidas por la guía o de ingeniería)** | Kernel DoG propio $k\times k$ con `cv::filter2D`, `bilateralFilter`, manipulación `bitwise_not`/`multiply`/`convertTo`, eco temporal en `std::deque`, plantilla `EcoBocetoT<M>`, sincronización `cv::ocl::finish()`, benchmark automatizado 23×3 + `nvidia-smi`, `Vista3D` PIMPL con `WImage3D` y prisma 6 caras texturizado (`spinOnce`), verificación pinhole `T37`, app Eco Boceto 1.3 (cambio de cámara, espejo frontal, watchdog 8 s, UI adaptable) y 76 pruebas automatizadas. |

---

## 8. Inventario del código fuente congelado

Total del código de producción y configuración: **4 427 líneas** (4 231 líneas de fuente C++/Java/XML + 196 líneas de CMake/Gradle). Ningún archivo se modificó tras las marcas de tiempo indicadas.

| Bloque | Archivo | Líneas | Rol principal |
|---|---|---:|---|
| **Escritorio C++** | `CMakeLists.txt` | 54 | Build portable C++17 (`vision.bin`, `pruebas.bin`, `OPTIONAL_COMPONENTS viz`). |
| **Escritorio C++** | `EcoBoceto.hpp` / `EcoBoceto.cpp` | 72 / 216 | Núcleo compartido: plantilla `EcoBocetoT<M>`, `kernelDoG()`, filtros y eco temporal. |
| **Escritorio C++** | `Rendimiento.hpp` / `Rendimiento.cpp` | 58 / 500 | Cronometraje síncrono (`ocl::finish()`), `/proc/self/status`, `nvidia-smi`, `--benchmark`. |
| **Escritorio C++** | `Vista3D.hpp` / `Vista3D.cpp` | 61 / 281 | Vista VTK (`cv::viz`) con PIMPL: plano `WImage3D`, prisma 6 caras `WMesh`, teclado y pinhole. |
| **Escritorio C++** | `Utilidades.hpp` / `Utilidades.cpp` | 73 / 278 | Modo heredado de siluetas (`GeneradorEstelas`, desenfoque normalizado, `blendLinear`). |
| **Escritorio C++** | `Principal.cpp` | 820 | CLI, bucle de captura, trackbars, tecla `b` (benchmark en vivo) y exportación de vídeo. |
| **Android C++/JNI** | `android/app/src/main/cpp/CMakeLists.txt` | 32 | Compila `libestelas.so` enlazando `../../../../EcoBoceto.cpp` + OpenCV Android SDK. |
| **Android C++/JNI** | `android/app/src/main/cpp/ProcesadorAndroid.hpp` / `.cpp` | 60 / 313 | Adaptador móvil `RGBA↔BGR`, 4 modos de vista (Original/Eco/Lado/9 Etapas) y benchmark CPU/OCL. |
| **Android C++/JNI** | `android/app/src/main/cpp/native-lib.cpp` | 148 | Puente JNI: `protegido<R, F>`, manejo de instancia vía `jlong` y métricas nativas. |
| **Android Java** | `android/app/src/main/java/ups/giiata/estelas/MainActivity.java` | 792 | Ciclo de vida, UI Eco Boceto 1.3, cambio de cámara + espejo, watchdog 8 s, registro CSV y `OnBackInvokedDispatcher`. |
| **Android Java** | `android/app/src/main/java/ups/giiata/estelas/Procesador.java` | 81 | Wrapper Java `synchronized` sobre los métodos `native` y `AutoCloseable`. |
| **Android Java** | `android/app/src/main/java/ups/giiata/estelas/VistaCamara.java` | 26 | Subclase ligera de `JavaCameraView` para exponer tamaño/orientación limpia. |
| **Android XML/Gradle** | `AndroidManifest.xml`, `activity_main.xml`, 7 `drawable/*.xml`, `color/texto_segmento.xml`, 4 archivos Gradle | 565 | Permiso único `CAMERA`, `<uses-native-library libOpenCL.so>`, layout con `saveEnabled="false"` y splits `arm64-v8a`/`x86_64`. |

---

## 9. Resultados experimentales reales (todos verificados en disco)

### 9.1 Escritorio — Hardware medido
Intel Core i7-11370H (4 núcleos / 8 hilos, 23 GiB RAM), NVIDIA GeForce RTX 3060 Laptop GPU (6144 MiB VRAM, 30 unidades de cómputo, OpenCL 3.0 CUDA, driver 620.70.06), CachyOS Linux, GCC 16.2.1, OpenCV 4.14.0 (TBB 2023.1, IPP 2026.0.0), VTK 9.7.1. Entrada: `vtest.avi` (40 fotogramas precargados en RAM, 100 fotogramas medidos tras calentamiento).

| Resolución | Configuración | CPU con IPP (ms) | CPU sin IPP (ms) | OpenCL total (ms: sub+núc+baj) | FPS mejor CPU → OpenCL | Speedup total vs. mejor CPU | Estado GPU |
|---|---|---:|---:|---:|---:|---:|---|
| 640×480 | Defecto ($k=11, d=9$) | 22,17 | 9,56 | **1,43** (0,23+0,97+0,21) | 103,4 → **679,4** | **6,7×** | P0 2010 MHz PCIe g4 |
| 640×480 | Carga máx. ($k=31, d=25$) | 137,06 | 26,48 | **1,89** (0,23+1,44+0,22) | 37,2 → **515,5** | **14,0×** | P0 1905 MHz PCIe g4 |
| 640×480 | Mediana 7 (sin kernel OCL) | 28,94 | 16,90 | **13,52** | 58,7 → 71,5 | **1,3×** | P5 442 MHz PCIe g2 |
| 640×480 | Ritmo cámara (30 FPS) | 21,36 | 8,98 | **8,83** | 111,1 → 109,8 | **1,0×** | P8 210 MHz PCIe g1 |
| 1280×720 | Defecto ($k=11, d=9$) | 64,21 | 25,73 | **2,99** (0,58+1,91+0,49) | 37,7 → **325,9** | **8,6×** | P0 1995 MHz PCIe g4 |
| 1280×720 | Carga máx. ($k=31, d=25$) | 392,84 | 62,53 | **4,56** (0,58+3,48+0,49) | 15,8 → **215,2** | **13,7×** | P0 1822 MHz PCIe g4 |
| 1920×1080 | Defecto ($k=11, d=9$) | 71,08 | 58,90 | **6,22** (1,26+3,92+1,06) | 16,8 → **158,6** | **9,5×** | P0 1980 MHz PCIe g4 |

- **Equivalencia CPU vs. OpenCL:** en defecto 640×480 `MAE = 0,0176`, `PSNR = 64,8 dB`, solo `0,019 %` de valores con diferencia $> 2$; en defecto 1280×720 `MAE = 0,0125`, `PSNR = 66,4 dB`.
- **Uso real de GPU (`nvidia_smi_monitor.csv` / `app_cpu_vs_opencl.txt`):** promedio de uso GPU **53,4 %** durante la ventana OpenCL (vs. 0,3 % CPU+IPP y 0,0 % CPU sin IPP); VRAM del proceso **146 MB** en OpenCL (0 MB en CPU); RAM pico 272,3 MB (OpenCL) vs. 103,5–104,1 MB (CPU).

### 9.2 Escritorio — Visualización 3D VTK (`resultados/etapa3/app_pantalla.txt`, 768×576)
- **VTK plano + OpenCL (dibuja Intel iGPU por defecto):** OpenCL cae a 13,26 ms → **25,5 FPS reales** (RAM 393,3 MB, VRAM 146 MB).
- **VTK plano + OpenCL + PRIME (dibuja NVIDIA RTX 3060):** OpenCL vuelve a 2,54 ms → **71,9 FPS reales** (RAM 515,3 MB, VRAM 298 MB); sin vsync: **118,2 FPS reales**.
- **VTK prisma rotando 30°/s (Intel):** CPU **17,7 FPS** vs. OpenCL **28,2 FPS**.
- **Precisión geométrica pinhole (`T37`):** error máximo de reproyección de esquinas $\le 2{,}45\text{ px}$ (umbral $< 2{,}5\text{ px}$).

### 9.3 Android — Samsung Galaxy A56 físico (SM-A566E, Exynos 1580, Xclipse 540, Android 17, ARM64)
OpenCV 4.14 informa `haveOpenCL()=0` pese a declararse `libOpenCL.so` en el manifiesto; toda ejecución móvil es **exclusivamente CPU**.

| Sesión / Archivo fuente | Condición | FPS pantalla | Nativo (ms) | Extremo a extremo (ms) | RAM (MB) | Térmico / Batería |
|---|---|---:|---:|---:|---:|---|
| **Eco Boceto 1.2 sostenida** (`registro_20261124_185633.csv`) | 13,4 min (779 s), 480×640, trasera | **29,7** | **21,0** | **32,7** | 271 (máx. 299) | Máx. «leve»; 31,4→33,7 °C |
| **Benchmark CPU Galaxy A56** (`benchmark_20261124_190021/`) | 640×480 / 1280×720 / 640×480@30 FPS | 54,0 / 19,6 / 46,3 | **18,45** / **51,73** / **21,45** | p95: 18,99 / 54,03 / 24,29 | 352 / 443 / 306 | Solo CPU (8 hilos TBB) |
| **Eco Boceto 1.3 inicial** (`registro_20261124_191811.csv`) | 15 cambios cámara, 480×640 (tras. 64 s / front. 98 s) | **29,4** (tras.) / **23,8** (front.) | **20,1** / **22,8** | 29,9 / 33,0 | 241 / 232 | «ninguno»; 10/10 cambios OK, PSS 210,4→202,5 MB |
| **Eco Boceto 1.3 final** (`registro_20261124_195314.csv`, APK `78abac0d…`) | 155 s en horizontal, 640×480, 4 cambios manuales | **24,1** (tras.) / **23,8** (front.) | **22,2** / **24,7** | 31,6 / 34,4 | 231 / 240 | «ninguno»; 0 recuperaciones falsas, `EN DIRECTO` en ~2,4 s |

- **Emulador Android 16 (`x86_64`, sin OpenCL):** benchmark CPU 640×480 = **18,28 ms** (47,1 FPS), 1280×720 = **58,98 ms** (16,3 FPS).

---

## 10. Limitaciones conocidas (declaradas con honestidad)

1. **Sin aceleración OpenCL en móvil:** el único teléfono físico probado (Samsung Galaxy A56, Exynos 1580 / Xclipse 540) no expone un runtime OpenCL utilizable para OpenCV 4.14 (`haveOpenCL()=0`). No existe medición CPU vs. GPU en móvil; el código mantiene el soporte OpenCL y la detección automática verificada en escritorio (`T42`).
2. **Sin webcam en el portátil:** las pruebas y demos de escritorio utilizan vídeo de archivo (`vtest.avi` / `vtest_x8.mp4`).
3. **Sin grabación de pantalla del teléfono físico:** por privacidad (sin rostros ni entorno doméstico), las imágenes de la app en el video-blog provienen del emulador y de una secuencia sintética, siempre rotuladas explícitamente. La captura `resultados/app_eco_boceto/telefono_fisico/02_vista_original.png` es **privada** (ignorada por Git y prohibida en cualquier entrega o ZIP).
4. **Fallo real de cámara en el teléfono:** la recuperación automática del watchdog se verificó en pruebas instrumentadas del emulador simulando el fallo, no forzando un bloqueo real de cámara en el A56.
5. **Inspección visual vertical del APK 1.3 final en el A56:** la barra superior corregida del APK final se verificó en horizontal en el A56 (`uiautomator`) y en vertical en el emulador; queda la mirada rápida en vertical del estudiante sobre el A56.
6. **VRAM móvil:** Android no reporta VRAM por proceso sin acceso *root*; solo se mide RAM (PSS/VmRSS) y estado térmico.

---

## 11. Estado de las 76 pruebas automatizadas

- **Escritorio — 45/45 aprobadas (`resultados/ctest.txt`, 49,36 s):**
  - `T01–T16` (16): modo siluetas (`GeneradorEstelas`, validación de entradas, parámetros, `blendLinear`).
  - `T17–T25` (9): modo Eco Boceto (kernel DoG suma cero, los 4 filtros, rampa, eco temporal, memoria).
  - `T26–T31` (6): pipeline dual CPU/OpenCL (equivalencia numérica, `ocl::finish()`, benchmark, `nvidia-smi`).
  - `T32–T39` (8): vista 3D VTK (`WImage3D`, prisma 6 caras, teclado, proyección pinhole `T37` $\le 2{,}45\text{ px}$).
  - `T40–T45` (6): cierre académico (fallback OpenCL `T42`, peso continuo DoG $g=1$ bit a bit `T45`, CLI y formatos).
- **Android — 31/31 instrumentadas aprobadas en emulador Android 16 (`resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml`):**
  - `ProcesadorTest` (9), `CicloDeVidaTest` (2), `InterfazTest` (11), `EfectoEnMovimientoTest` (1), `CambioDeCamaraTest` (8).
  - **Incidencia resuelta y conservada:** la primera ejecución de 1.3 obtuvo `30/31` por una condición de carrera en la prueba del botón Atrás (Android descartaba la pulsación mientras se cerraba el diálogo de ayuda). Se corrigió esperando a que la actividad recuperara el foco; la segunda ejecución aprobó **31/31** (`failures="0" errors="0"`).

---

## 12. Evidencias primarias en disco vs. resultados solamente documentados

> **Regla de integridad:** ningún asistente ni el estudiante debe presentar un resultado de la segunda columna como si tuviese un log crudo recién ejecutado.

| Conjunto / Validación | Clasificación | Respaldo exacto |
|---|---|---|
| 45/45 pruebas de escritorio con OpenCV 4.14 | **Evidencia primaria en disco** | `resultados/ctest.txt`, `resultados/salida_pruebas.txt`, `resultados/reporte_pruebas.md` |
| 31/31 pruebas instrumentadas Android 1.3 (emulador) | **Evidencia primaria en disco** | `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml` |
| Benchmarks escritorio (2 corridas), perfil, `nvidia-smi` y VTK | **Evidencia primaria en disco** | `resultados/etapa2/benchmark*/`, `nvidia_smi_monitor.csv`, `etapa3/app_pantalla.txt` |
| Sesiones Galaxy A56 1.2, 1.3 inicial y 1.3 final + benchmark CPU | **Evidencia primaria en disco** | `resultados/app_eco_boceto/telefono_fisico/` y `telefono_fisico_1.3/` (CSVs + `benchmark_android.*`) |
| 45/45 escritorio con OpenCV 5.0 y con ASan + UBSan | **Solo documentado en texto** | `docs/PRUEBAS.md` (§A) y `docs/entrega/REVISION_FINAL_PARTE_I.md` (§6) — sin log crudo en `resultados/` |
| Corridas intermedias Android `17/17` (1.2) y `27/27` (1.3 inicial) | **Solo documentado en texto** | `docs/APP_ECO_BOCETO.md` y `INFORME_PARTE_I.md` — sustituidas por el XML final `31/31` |
| Inspección visual personal en Galaxy A56 (espejo, estelas, orientación, ajustes en 1.3 inicial) | **Observación visual personal (sin grabación)** | Declarada como observación a simple vista en `telefono_fisico_1.3/README.md` |

---

## 13. Identidad técnica congelada (rama, commit, versiones y SHA-256)

- **Repositorio:** `https://github.com/JosueSaenz2006/C-plus-plus-es-clave` (subcarpeta `INTERCICLO/Proyecto-Interciclo-Estelas`).
- **Rama activa:** `feat/eco-boceto-camera-switch` (base `HEAD`: `c1fec53e8ac7f0e1c3f3a77ced8d9b9aa11fe3ec`; cambios de Eco Boceto 1.3 y documentación pendientes de commit autorizado).
- **Versiones de OpenCV y herramientas:**
  - Escritorio principal: **OpenCV 4.14.0** (con OpenCL, TBB 2023.1, IPP 2026.0.0, VTK **9.7.1**).
  - Escritorio secundario (compatibilidad verificada): **OpenCV 5.0.0** del sistema.
  - Android: **OpenCV Android SDK 4.14.0**, NDK `30.0.16248370`, CMake `3.22.1`, AGP `9.5.2`, SDK objetivo/prueba Android 16 (emulador) y Android 17 (Galaxy A56).
- **APK ARM64 validado (teléfono físico):** `android/app/build/outputs/apk/debug/app-arm64-v8a-debug.apk` (copia idéntica en `ENTREGA_PARTE_I/apk/`).
  - Paquete: `ups.giiata.estelas` · Versión: `1.3-eco-boceto` (`versionCode=4`) · Permiso único: `android.permission.CAMERA` · Firma debug v2 verificada (`apksigner`).
  - Tamaño: **27 716 802 bytes** (`2026-11-24 19:47:06`).
  - SHA-256: `78abac0d1c3a57814de7271ee2fd3509d19985f733d8ae90b74609d112f0fc6d`.
- **APK x86_64 (solo emulador):** `app-x86_64-debug.apk`, **63 535 673 bytes**, SHA-256: `16fe20f2867e6b534db9dfd5921be3f0405097a2b71ed1854d0750369e4eb68e`.

---

## 14. Estado actual de cumplimiento de la rúbrica (resumen estricto)

*(Auditoría detallada en `CHECKLIST_ENTREGA_30_NOVIEMBRE.md`.)*

| Bloque y criterio | Peso | Estado real | Riesgo |
|---|---:|---|---|
| **Sistema (15 pts):** 1. Arquitectura Multiplataforma | 20 % | **Parcialmente cumplido** (sin OpenCL utilizable en el A56) | Medio |
| **Sistema (15 pts):** 2. Calidad y Diseño del Efecto | 25 % | **Cumplido** técnicamente (usar `vtest` si no hay webcam en portátil) | Bajo |
| **Sistema (15 pts):** 3. Benchmark OpenCL T-API | 25 % | **Parcialmente cumplido** (100 % escritorio; solo CPU en móvil; recordar `prime-run`) | Medio |
| **Sistema (15 pts):** 4. Integración Espacial 3D VTK | 30 % | **Cumplido** (ensayar vista «Etapas» en vivo en A56) | Bajo–Medio |
| **Informe/Video (5 o 4 pts):** 1. Descripción + Web 2.0 | 35 % | **Parcialmente cumplido** (faltan 5 marcas `[COMPLETAR]` y publicar URL) | Alto si no se cierra |
| **Informe/Video:** 2. Resultados, gráficas y matemática | 25 % | **Cumplido** en borrador (verificar render LaTeX en Web 2.0) | Bajo |
| **Informe/Video:** 3. Redacción, citas y esquema | 20 % | **Parcialmente cumplido** (completar aportes personales en §14) | Bajo–Medio |
| **Informe/Video:** 4. Video-blog en inglés | 20 % | **Pendiente** (guion final listo; falta grabar 3 tomas + narración + subir) | **CRÍTICO** |
| **Factor de Sustentación Individual** | ×0,0–1,0 | **Pendiente de práctica oral del estudiante** | **MÁXIMO** |

---

## 15. Pendientes reales antes del 30 de noviembre de 2026

1. **Confirmar con el Ing. Vladimir Robles Bykbaev:** plataforma Web 2.0 aceptada (Notion vs. Google Sites), entregables exactos para AVAC, fecha/hora de demostración, número de grupo y puntuación exacta del bloque Informe/Video (5 vs. 4 pts).
2. **Grabar y publicar el video-blog en inglés:** usar `GUION_VIDEO_FINAL_GRABACION.md` + `PRODUCCION_VIDEO/` (`S2_depuracion.mkv`, `S4_cpu_opencl.mkv`, `S5_prisma_prime.mkv`, narración `S1.wav`–`S7.wav`, ensamblado con `construir_video.py` y subida como «no listado»). **No recompilar `./build/vision.bin`.**
3. **Cerrar el informe y publicar Web 2.0:** completar las marcas `[COMPLETAR]`/`[POR CONFIRMAR]` en `docs/entrega/INFORME_PARTE_I.md`, redactar la respuesta personal H4 de uso de IA en `BANCO_PREGUNTAS_SUSTENTACION.md` y `SIMULACRO_SUSTENTACION.md`, regenerar `ENTREGA_PARTE_I/` y publicar el sitio Web 2.0.
4. **Ensayar la defensa oral y la demo en vivo:** estudiar `MANUAL_ESTUDIO_ECO_BOCETO_1_3.md`, los 6 bloques de `CODIGO_AVANZADO_EXPLICADO.md`, practicar el `SIMULACRO_SUSTENTACION.md` en voz alta y ensayar `GUIA_DEMOSTRACION.md` con cargador conectado, `prime-run` y el Galaxy A56 (incluyendo mirada rápida en vertical del APK 1.3 final y la vista «Etapas del boceto»).
5. **Cierre en Git (solo rama local):** todas las capturas personales de `telefono_fisico/*.png` (incluida `02_vista_original.png`) y `CONTEXTO_ESTUDIO_CHATGPT/` + `.zip` quedaron excluidas en `.gitignore`, conservando los CSV y evidencias técnicas en el commit local de `feat/eco-boceto-camera-switch` (sin merge ni push hasta nueva autorización).

---

## 16. Separación explícita: Parte I vs. Parte II del Proyecto Integrador

| Dimensión | **Parte I — Interciclo (ESTE PROYECTO)** | **Parte II — Examen Final (FUERA DE ALCANCE AQUÍ)** |
|---|---|---|
| **Tema** | Efecto visual en tiempo real (**Eco Boceto 1.3**): kernel DoG propio, OpenCL T-API, VTK 3D y Android JNI. | Sistema distribuido de traducción de **Lengua de Señas Americana (ASL)** con inclusión educativa. |
| **Unidades** | Unidades 1 y 2 (formación de imagen, pinhole, color, histogramas, filtros espaciales, convolución, morfología, OpenCL, VTK). | Unidades 3 y 4 (segmentación de mano, descriptores de forma / Momentos de Hu / *Shape Signature* / FFT, clasificación SVM/KNN, dataset Kaggle 26K ASL, bot de Telegram de alerta silenciosa). |
| **Fecha límite** | **30 de noviembre de 2026** (semana de revisión de interciclo). | Fin de ciclo (enero/febrero 2027). |
| **Estado** | **Código congelado y validado**; en fase exclusiva de estudio, video-blog y sustentación. | **No iniciada en esta carpeta**; no debe mezclarse código, datasets, informes ni respuestas orales con la Parte I. |

---

## Nota para cualquier asistente que lea este contexto

1. **No propongas refactorizar ni recompilar** Eco Boceto 1.3 salvo que el estudiante pida explícitamente levantar la congelación.
2. **Cita únicamente cifras verificadas** en los archivos CSV/MD/XML del paquete; distingue siempre entre evidencia primaria en disco y resultados solo documentados.
3. **Respeto de privacidad:** nunca incluir ni solicitar `02_vista_original.png`, rutas personales ni datos del teléfono; las imágenes del video-blog corresponden al emulador y a la secuencia sintética.
4. **Enfócate en ayudar al estudiante a:** dominar la matemática y el código línea por línea, practicar repreguntas orales del docente (Factor $0{,}0\text{–}1{,}0$) y grabar con soltura el video-blog en inglés.
