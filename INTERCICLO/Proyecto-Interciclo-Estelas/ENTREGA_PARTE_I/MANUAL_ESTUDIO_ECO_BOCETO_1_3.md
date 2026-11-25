# Manual de Estudio Integral — Eco Boceto 1.3 (Proyecto Integrador, Parte I)

> **Propósito:** guía autosuficiente para dominar, reproducir desde cero y sustentar ante el Ing. Vladimir Robles Bykbaev toda la matemática, los algoritmos y el código congelado de **Eco Boceto 1.3** (Parte I: Unidades 1 y 2).
> **Documentos complementarios:** [CODIGO_AVANZADO_EXPLICADO.md](evidencias/docs/entrega/CODIGO_AVANZADO_EXPLICADO.md) · [BANCO_PREGUNTAS_SUSTENTACION.md](BANCO_PREGUNTAS_SUSTENTACION.md) · [SIMULACRO_SUSTENTACION.md](SIMULACRO_SUSTENTACION.md) · [Diagnóstico OpenCL móvil](evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md)
> **Alcance:** exclusivamente Parte I (código congelado en `feat/eco-boceto-camera-switch`, base `c1fec53`). No incluye la Parte II (ASL).

---

## Parte A — Matriz de Correspondencia Académica (Materiales del Docente vs. Eco Boceto 1.3)

**Regla de honestidad académica:** solo se atribuyen al docente los conceptos, fórmulas y funciones que figuran literalmente en sus materiales revisados:
- `VISION-MATERIAL/MATERIAL DE CLASE/Unidad-1.pdf` (26 diapositivas)
- `VISION-MATERIAL/MATERIAL DE CLASE/Fundamentos-Conformación-Imágenes-2024-04-06-Nota-17-26.pdf`
- `VISION-MATERIAL/MATERIAL DE CLASE/CLASE3 PRESENCIAL XD/26.10.15.clase.vision.txt`
- `VISION-MATERIAL/MATERIAL DE CLASE/Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (v1.1, «Visión por computador en Android con OpenCV y OpenCL»)
- `C++/CODIGO VLADIMIR/Ejemplo-0` a `Ejemplo-7`
- `Guia-Practicas-UNIDAD-1.pdf` (Práctica 1-1), `Guia-Practicas-UNIDAD-2.pdf` (Práctica 2-1) y `Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf` (Práctica 2-2)

Todo lo marcado como **Extensión propia / guía** no aparece en los ejemplos base del profesor y debe defenderse como aporte del proyecto.

| # | Tema estudiado | Fuente académica exacta | Ejemplo del profesor | Función en nuestro proyecto | Archivo y líneas (1.3 congelada) | Explicación matemática | Explicación del código | Diferencias docente vs. Eco Boceto 1.3 |
|---|---|---|---|---|---|---|---|---|
| 1 | Representación digital, muestreo, cuantificación y memoria | `Unidad-1.pdf` (§1.4, pp. 15–18); `Fundamentos-Conformación-Imágenes-2024-04-06-Nota-17-26.pdf` | `Ejemplo-1` (`Principal.cpp`: `imread`, `rows`, `cols`, `channels`); `Ejemplo-2` (`Principal.cpp.profesor`: `VideoCapture`, `flip`) | `EcoBocetoT::procesar`, `ParametrosEco::capacidadBuffer`, `main` | [`EcoBoceto.cpp:45-47,160-163`](codigo/EcoBoceto.cpp#L45-L47), [`Principal.cpp:329-348,452-458`](codigo/Principal.cpp#L452-L458) | $G = 2^k$, $b = M \times N \times k$ bits; Nyquist $f_s > 2f_{\max}$; memoria en bytes $= M \cdot N \cdot c \cdot \text{bytes}$ | Valida `CV_8UC3` (3 canales × 8 bits), acota el búfer a $(N-1)\Delta+1 \le 81$ fotogramas y captura con `video >> frame` | El docente no valida `frame.empty()` ni `isOpened()` en `Ej. 2/5`; nosotros sí validamos entrada, tipo y límite de memoria del búfer. |
| 2 | Modelo Pinhole y transformaciones extrínsecas | `Unidad-1.pdf` (§1.3, pp. 11–14); `26.10.15.clase.vision.txt` (`mext`, `mint`, `u=z[0]/z[2]`) | Apunte de Clase 3 en Python/NumPy (`mext`, `mint`, `Pw`, `Pc`) | `proyectar`, `poseCamara`, `poseObjeto`, `Vista3D::intrinsecos` | [`Vista3D.cpp:69-92,256-265`](codigo/Vista3D.cpp#L69-L92) | $s[u,v,1]^T = K[R\mid t]P_w$, con $f = (H/2)/\tan(15^\circ)$ | Calcula `c = camara.inv() * puntoMundo` y divide por `c[2]` usando la matriz $K$ real de VTK | El docente calcula una proyección estática 3D→2D de un punto en Python; nosotros proyectamos esquinas del plano VTK en C++ y verificamos error $\le 2{,}45\text{ px}$ (T37). |
| 3 | Espacios de color (BGR, Gris, RGBA; HSV) | `Unidad-1.pdf` (§1.5, pp. 19–24); `Guia-Practicas-UNIDAD-2.pdf` (Parte 1) | `Ejemplo-2` (`COLOR_BGR2GRAY`), `Ejemplo-3` (`COLOR_BGR2HSV`, `inRange`) | `EcoBocetoT::bocetar`, `ProcesadorAndroid::procesar` | [`EcoBoceto.cpp:100,150`](codigo/EcoBoceto.cpp#L100), [`ProcesadorAndroid.cpp:128,181`](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L128) | $I = 0{,}299R + 0{,}587G + 0{,}114B$; conversión 3↔4 canales | Convierte BGR→gris para filtrar, gris→BGR para multiplicar por la base, y RGBA↔BGR en Android | No usamos HSV ni `inRange` (porque el efecto no segmenta por color de ropa; funciona con cualquier escena). |
| 4 | Ecualización adaptativa de histograma (CLAHE) | `Unidad-1.pdf` (PDI); `Ejemplo-4` (`equalizeHist`); `Ejemplo-5` (`createCLAHE`) | `Ejemplo-5` (`Principal.cpp.profesor:37-41`: `createCLAHE`, `setClipLimit(40)`, `Size(8,8)`) | Filtro 1 en `EcoBocetoT::bocetar` | [`EcoBoceto.cpp:106-110`](codigo/EcoBoceto.cpp#L106-L110) | Ecualización local por mosaicos $8\times 8$ con recorte de histograma $\text{clipLimit} = \text{clahe}/10$ | Si `clahe > 0` aplica CLAHE; si es `0` hace `copyTo` para evitar aliasing de memoria con la siguiente etapa | El profesor usa `clipLimit = 40` fijo en imagen estática; nosotros lo hacemos ajustable en vivo (`0..4.0`) y compatible con `UMat`. |
| 5 | Filtro de mediana | `Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf` (Fig. 2 y tabla Álgebra Lineal); `Ejemplo-5` | `Ejemplo-5` (`Principal.cpp.profesor:123`: `medianBlur(gris, media, 5)`) | Filtro 2 en `EcoBocetoT::bocetar` | [`EcoBoceto.cpp:113-117`](codigo/EcoBoceto.cpp#L113-L117) | Filtro no lineal de orden: reemplaza cada píxel por el valor central de su ventana $m\times m$ ordenada | Ventana impar `1..15` (`1` = apagado); avisa en pantalla si $m > 5$ en OpenCL | El profesor usa ventana fija `5` en CPU; nosotros añadimos control en vivo y detección de fallback OpenCL para $m \ge 7$. |
| 6 | Filtro bilateral | `Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf` (p. 4, control de carga y Fig. 2) — *no aparece en `Ejemplo-0..7`* | **Extensión pedida por la guía** (sin ejemplo `.cpp` del docente) | Filtro 3 en `EcoBocetoT::bocetar` | [`EcoBoceto.cpp:17,121-125`](codigo/EcoBoceto.cpp#L121-L125) | $w(p,q)=e^{-\|p-q\|^2/2\sigma_s^2}e^{-(I_p-I_q)^2/2\sigma_c^2}$, $\sigma_s=d/3$, $\sigma_c=30$ | Suaviza texturas de baja amplitud preservando bordes fuertes antes del DoG; principal control de saturación CPU | Extensión exigida por la guía para estilo *Sketch* y saturación dinámica (`d = 0..25`). |
| 7 | Convolución, derivadas, Gaussiana y bordes (Laplaciano → DoG) | `Ejemplo-6` (`GaussianBlur`, `Sobel`), `Ejemplo-7` (`Laplacian`); `Guia-Proyecto-Integrador` (p. 4: `filter2D`, kernel propio) | `Ejemplo-6` (`GaussianBlur`, `Sobel`); `Ejemplo-7` (`Laplacian`) | `ParametrosEco::kernelDoG` y `filter2D` en `bocetar` | [`EcoBoceto.cpp:16,80-94,130`](codigo/EcoBoceto.cpp#L80-L94) | $h = g\left(\frac{G_{\sigma_1}}{\sum G_{\sigma_1}}-\frac{G_{\sigma_2}}{\sum G_{\sigma_2}}\right)$, $\sigma_2=\frac{k-1}{6}$, $\sigma_1=\frac{\sigma_2}{1{,}6}$, $\sum h = 0$ | Construye el kernel DoG $k\times k$ en `CV_64F`, escala por $g$, pasa a `CV_32F` y aplica `filter2D(..., CV_32F, h)` | El docente usa `Sobel` y `Laplacian` predefinidos; nosotros diseñamos un kernel DoG propio (aproximación al LoG de Marr–Hildreth) con tamaño $k$ y peso $g$ en vivo. |
| 8 | Manipulación de píxeles, umbralización y composición del papel | `Guia-Proyecto-Integrador` (p. 6: `NOT`, umbral, manipulación de píxeles); `Guia-Practicas-UNIDAD-2.pdf` (fusión algebraica) | `Ejemplo-2..5` (`at<>`), `Ejemplo-6` (`addWeighted`) | Rampa de trazo y papel en `EcoBocetoT::bocetar` | [`EcoBoceto.cpp:18,133-155`](codigo/EcoBoceto.cpp#L133-L155) | $D=\min(255,50\max(0,-gE-\tau))$; $P=255-D_{\text{dil}}$; $B=cI+255(1-c)$; $S=(B\odot P)/255$ | `convertTo` + `threshold(THRESH_TOZERO)` + `convertTo(CV_8U)` + `bitwise_not` + `multiply` | En lugar de umbral binario duro, usamos rampa lineal saturada y multiplicación tipo grafito sobre papel con % de color regulable. |
| 9 | Morfología matemática (dilatación, apertura, cierre) | `Ejemplo-7` (`getStructuringElement`, `morphologyEx`); `Guia-Practicas-UNIDAD-2.pdf` (Parte 3) | `Ejemplo-7` (`Principal.cpp:31,110`: `MORPH_CROSS`, `MORPH_ERODE`) | Filtro 4 en `EcoBocetoT::bocetar` (y limpieza en `Utilidades::segmentar`) | [`EcoBoceto.cpp:141-143`](codigo/EcoBoceto.cpp#L141-L143), [`Utilidades.cpp:102-126`](codigo/Utilidades.cpp#L102-L126) | $(D \oplus B)(x) = \max_{b\in B} D(x-b)$ con elemento elíptico $s\times s$ | Dilata los trazos `trazos` para controlar el grosor del lápiz; normaliza $s$ impar $\ge 1$ | El `Ejemplo 7` permite `Size(0,0)` en trackbar (lanza excepción) y erosiona; nosotros validamos `clamp | 1` y dilatamos el trazo. |
| 10 | Eco temporal (búfer circular ponderado) | **Extensión propia** (inspirada en efecto visual de referencia; apoyada en `addWeighted` de `Ej. 6/7` y `anterior = gris.clone()` de `Ej. 5`) | Solo antecedente mínimo en `Ej. 5` (`anterior = gris.clone()`) y `Ej. 6` (`addWeighted`) | `ParametrosEco::pesos`, `EcoBocetoT::procesar` | [`EcoBoceto.cpp:45-73,173-195`](codigo/EcoBoceto.cpp#L45-L73) | $O(t)=\sum_{k=0}^{N-1} w_k S(t-k\Delta)$, $w_0=\alpha$, $w_k=\frac{1-\alpha}{N-1}$, $\sum w_k = 1$ | `std::deque<M>` acotado, suma acumulada en `CV_32FC3` con `addWeighted` y un único redondeo final a `CV_8UC3` | Totalmente propio: el docente solo resta dos fotogramas consecutivos (`absdiff`). |
| 11 | Pipeline dual CPU (`Mat`) vs. OpenCL T-API (`UMat`) y benchmarking | `Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (§ «[2] OpenCL via UMat»); `Guia-Proyecto-Integrador` (p. 3–4, 7) | Tutorial C++ (`getUMat`, `ocl::haveOpenCL`, `setUseOpenCL`, `std::chrono` en CPU) | `EcoBocetoT<M>`, `medirPipeline`, `compararPipelines`, `ejecutarBenchmark` | [`EcoBoceto.hpp:50-72`](codigo/EcoBoceto.hpp#L50-L72), [`Rendimiento.cpp:68-214,300-500`](codigo/Rendimiento.cpp#L68-L214) | $T = T_{\text{subida}} + T_{\text{núcleo}} + T_{\text{bajada}}$; $S = T_{\text{CPU,mejor}} / T$; MAE y PSNR | Plantilla única para `Mat`/`UMat`, `copyTo` explícito + `ocl::finish()`, calentamiento $\ge \max(30,\text{búfer},1\text{ s})$, mediana/p95, RAM/VRAM | El tutorial usa `getUMat` (sin separar transferencias), no llama a `ocl::finish()` y solo mide CPU; nosotros medimos cada tramo, IPP vs. sin IPP y validamos uso real con `nvidia-smi`. |
| 12 | Visualización 3D interactiva con VTK (`cv::viz`) | `Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (§ «[3] VTK / cv::viz»); `Guia-Proyecto-Integrador` (p. 4, 7) | Tutorial C++ (`Viz3d`, `WCoordinateSystem`, `WText`, `WMesh` triángulo estático, `spin()`) | `carasPrisma`, `mallaPrisma`, clase `Vista3D` | [`Vista3D.hpp:22-61`](codigo/Vista3D.hpp#L22-L61), [`Vista3D.cpp:15-281`](codigo/Vista3D.cpp#L15-L281) | Poses afines $[R\mid t]$ (`Affine3d`), rotación $R_y(\theta)$, mapeo $(s,t)=((u+\tfrac12)/W,(v+\tfrac12)/H)$ | Plano `WImage3D` y prisma 6 caras `WMesh` (24 vértices, 12 triángulos) con `spinOnce(1, true)`, sin bloqueo, y EGL fuera de pantalla | El tutorial muestra geometría estática con `spin()` bloqueante; nosotros actualizamos textura en tiempo real, giramos por $\Delta t$ y verificamos pinhole contra el render. |
| 13 | App móvil Android nativa con C++ y JNI | `Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (§3.1–3.8); `Guia-Proyecto-Integrador` (p. 4, 7) | Tutorial Android (`CameraActivity`, `JavaCameraView`, `CvCameraViewListener2`, `getNativeObjAddr()`, `native-lib.cpp`, `CMakeLists.txt`) | `MainActivity`, `Procesador`, `VistaCamara`, `native-lib.cpp`, `ProcesadorAndroid` | [`MainActivity.java:65-792`](codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L65-L792), [`Procesador.java:11-81`](codigo/android/app/src/main/java/ups/giiata/estelas/Procesador.java#L11-L81), [`native-lib.cpp:59-146`](codigo/android/app/src/main/cpp/native-lib.cpp#L59-L146), [`ProcesadorAndroid.cpp:125-195`](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L125-L195) | Cruce JNI por puntero `jlong` sin copiar píxeles; `int[17]` → `double[7]`; CPU % $= 100\cdot\Delta t_{\text{CPU}}/\Delta t_{\text{real}}$ | Reutiliza el mismo `EcoBoceto.cpp` vía `opencv_java` (una sola copia de OpenCV), detecta OpenCL real por hilo, añade UI Eco Boceto 1.3 (cambio de cámara, espejo, watchdog 8 s) y CSV | El tutorial aplica Canny fijo en `native-lib.cpp`, enlaza `find_package(OpenCV)` sin componente y no tiene cambio de cámara ni telemetría; nosotros separamos `ProcesadorAndroid`, protegemos excepciones, medimos CPU/RAM/térmico y añadimos cambio de cámara con recuperación. |
| 14 | Estructura de proyecto C++ / CMake / UI trackbars | `Ejemplo-0` (`Utilidades.hpp/.cpp`, `Principal.cpp`); `Ejemplo-3` (`createTrackbar`); `Ejemplo-5..7` (lienzo) | `Ejemplo-0`, `Ejemplo-3`, `Ejemplo-5`, `Ejemplo-7` | `CMakeLists.txt`, `crearControlesEco`, `pegarEnLienzo` | [`CMakeLists.txt:1-46`](codigo/CMakeLists.txt#L1-L46), [`Principal.cpp:82-157`](codigo/Principal.cpp#L82-L157) | — | Mantiene `vision.bin`, `Principal.cpp`, `createTrackbar`/`getTrackbarPos` y lienzos `copyTo(Rect)` | Sin rutas fijas (`$HOME/...`), CMake portable con `OPTIONAL_COMPONENTS viz` y 45 pruebas CTest. |

---

## Parte B — Manual Progresivo de Estudio (18 Temas)

---

### Tema 1. Adquisición y representación digital de imágenes

#### 1. Teoría
Una imagen digital es una función discreta $I(r, c)$ muestreada sobre una rejilla de $M$ filas y $N$ columnas y cuantificada a $G = 2^k$ niveles por canal (`Unidad-1.pdf`, §1.4). Para evitar *aliasing* (efecto Moiré), el teorema de Nyquist–Shannon exige muestrear a $f_s > 2f_{\max}$. En OpenCV, cada fotograma de cámara o vídeo se almacena como matriz `cv::Mat` de tipo `CV_8UC3` (3 canales BGR de 8 bits sin signo, $0\dots 255$) en escritorio o `CV_8UC4` (RGBA) desde Camera2 en Android.

#### 2. Fórmulas
$$G = 2^k, \qquad b = M \times N \times k \text{ (bits)}, \qquad \text{Bytes} = M \times N \times C \times \text{bytes/canal}$$
En nuestro eco temporal con $B = (N-1)\Delta + 1$ fotogramas en el búfer:
$$\text{RAM}_{\text{búfer}} = B \times M \times N \times 3 \text{ bytes}$$

#### 3. Ejemplo numérico sencillo
A resolución $640 \times 480$ en BGR de 8 bits ($C=3$, $k=24$ bits):
- 1 fotograma: $640 \times 480 \times 3 = 921\,600\text{ bytes} \approx 0{,}88\text{ MiB}$.
- Con el búfer máximo de Eco Boceto ($N=9, \Delta=10 \Rightarrow B = 8 \times 10 + 1 = 81$ fotogramas):
  $81 \times 921\,600 = 74\,649\,600\text{ bytes} \approx 71{,}2\text{ MiB}$ (o $\approx 74{,}6\text{ MB}$ decimales).

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:45-47`](codigo/EcoBoceto.cpp#L45-L47) y [`EcoBoceto.cpp:160-163`](codigo/EcoBoceto.cpp#L160-L163):
```cpp
int ParametrosEco::capacidadBuffer() const{
    return (std::clamp(capas, 1, MAX_CAPAS) - 1) * std::clamp(separacion, 1, MAX_SEPARACION) + 1;
}
// En EcoBocetoT<M>::procesar:
if(frame.empty() || frame.type() != CV_8UC3){
    return M();
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué el búfer necesita $(N-1)\Delta + 1$ fotogramas y no solo $N$?
  **R:** Porque el vídeo llega fotograma a fotograma; para acceder al instante $t-(N-1)\Delta$ sin descartar los intermedios necesitamos retener los $(N-1)\Delta$ anteriores más el actual.
- **P:** ¿Cuánto pesa el búfer máximo a $1280\times 720$ BGR?
  **R:** $81 \times 1280 \times 720 \times 3 = 223\,948\,800\text{ bytes} \approx 213{,}6\text{ MiB}$ (en modo OpenCL vive en la VRAM).

---

### Tema 2. Modelo Pinhole (cámara estenopeica)

#### 1. Teoría
El modelo *pinhole* (`Unidad-1.pdf`, §1.3) proyecta un punto 3D del mundo $P_w = (X_w, Y_w, Z_w)^T$ hacia un píxel 2D $(u, v)$ en dos pasos: primero cambia del sistema del mundo al sistema de la cámara mediante la matriz extrínseca $[R \mid t]$ (orientación y traslación), y luego aplica proyección perspectiva dividida por profundidad $Z_c$ y escalada por la matriz intrínseca $K$ (distancias focales $f_x, f_y$ y punto principal $c_x, c_y$).

#### 2. Fórmulas
$$P_c = R P_w + t = [R \mid t]\begin{bmatrix}P_w \\ 1\end{bmatrix}, \qquad s\begin{bmatrix}u\\v\\1\end{bmatrix} = K P_c = \begin{bmatrix}f_x & 0 & c_x \\ 0 & f_y & c_y \\ 0 & 0 & 1\end{bmatrix}\begin{bmatrix}X_c\\Y_c\\Z_c\end{bmatrix}$$
$$u = f_x \frac{X_c}{Z_c} + c_x, \qquad v = f_y \frac{Y_c}{Z_c} + c_y, \qquad f = \frac{H/2}{\tan(\text{FOV}_y/2)}$$

#### 3. Ejemplo numérico sencillo
En nuestra ventana VTK de $1280\times 720$ con $\text{FOV}_y = 30^\circ$:
- $f = \frac{360}{\tan 15^\circ} = \frac{360}{0{,}26795} \approx 1343{,}5\text{ px}$, $(c_x, c_y) = (640, 360)$.
- Sea un punto ya en coordenadas de cámara $P_c = (2{,}0,\ -1{,}5,\ 6{,}6)$ (esquina superior derecha del plano a $6{,}6$ unidades):
  $$u = 1343{,}5 \cdot \frac{2{,}0}{6{,}6} + 640 \approx 1047{,}1\text{ px}, \qquad v = 1343{,}5 \cdot \frac{-1{,}5}{6{,}6} + 360 \approx 54{,}7\text{ px}.$$

#### 4. Fragmento real del proyecto
[`Vista3D.cpp:89-92`](codigo/Vista3D.cpp#L89-L92) y [`Vista3D.cpp:256-261`](codigo/Vista3D.cpp#L256-L261):
```cpp
Point2d proyectar(const Matx33d &K, const Affine3d &camara, Vec3d puntoMundo){
    Vec3d c = camara.inv() * puntoMundo; // mundo -> cámara: R^T (P - C)
    return Point2d(K(0, 0) * c[0] / c[2] + K(0, 2), K(1, 1) * c[1] / c[2] + K(1, 2));
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué se usa `camara.inv()` en `proyectar()`?
  **R:** Porque `viz::Viz3d::getViewerPose()` devuelve la pose **cámara → mundo** (`[R_c | C]`); para transformar un punto del mundo al marco de la cámara necesitamos su inversa **mundo → cámara**: $P_c = R_c^T(P_w - C)$.
- **P:** ¿Cómo demostraron que VTK respeta este modelo?
  **R:** En T37 proyectamos las 4 esquinas del plano con $K$ y la pose real de VTK y las comparamos contra el render real: error de $1{,}81\text{ px}$ de frente, $2{,}45\text{ px}$ a $35^\circ$ y $1{,}94\text{ px}$ con cámara oblicua.

---

### Tema 3. Espacios de color

#### 1. Teoría
Un espacio de color define cómo se representan los tonos (`Unidad-1.pdf`, §1.5):
- **RGB/BGR:** aditivo orientado a hardware (OpenCV usa orden BGR por convención histórica).
- **RGBA:** añade canal alfa de transparencia (así entrega los fotogramas `JavaCamera2View` en Android).
- **Escala de grises:** un único canal de luminancia ponderado según la sensibilidad del ojo humano (más sensible al verde).
- **HSV:** separa tono ($H$), saturación ($S$) y brillo ($V$), útil para segmentación por color (`Ejemplo 3`), aunque **no** se usa en Eco Boceto porque queremos detectar bordes de cualquier color.

#### 2. Fórmulas
$$I = 0{,}299\,R + 0{,}587\,G + 0{,}114\,B$$

#### 3. Ejemplo numérico sencillo
Un píxel BGR $= (153, 51, 204)$ (es decir $R=204, G=51, B=153$, el mismo ejemplo de `Unidad-1.pdf`, p. 24):
$$I = 0{,}299(204) + 0{,}587(51) + 0{,}114(153) = 60{,}996 + 29{,}937 + 17{,}442 = 108{,}375 \approx 108.$$

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:100`](codigo/EcoBoceto.cpp#L100) y [`ProcesadorAndroid.cpp:128,181`](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L128):
```cpp
cvtColor(frame, gris, COLOR_BGR2GRAY);          // EcoBoceto.cpp:100
cvtColor(rgba, bgr, COLOR_RGBA2BGR);            // ProcesadorAndroid.cpp:128
cvtColor(*mostrada, salidaRgba, COLOR_BGR2RGBA); // ProcesadorAndroid.cpp:181
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué Android convierte RGBA → BGR antes de llamar a `EcoBoceto` y luego BGR → RGBA?
  **R:** Para reutilizar exactamente el mismo `EcoBoceto.cpp` del escritorio (que espera `CV_8UC3` BGR de `VideoCapture`) sin duplicar ni ramificar el algoritmo.

---

### Tema 4. Histogramas y CLAHE

#### 1. Teoría
El histograma $h(r_k)$ cuenta cuántos píxeles tienen intensidad $r_k \in [0, 255]$. La ecualización global (`equalizeHist`, `Ejemplo 4`) usa la función de distribución acumulada (CDF) para expandir el contraste global, pero en escenas con sombras y luces fuertes satura unas zonas y amplifica ruido en áreas planas. **CLAHE** (*Contrast Limited Adaptive Histogram Equalization*, `Ejemplo 5`) divide la imagen en bloques ($8\times 8$), recorta cada histograma en un límite (`clipLimit`) redistribuyendo el exceso entre todos los bins, e interpola bilinealmente entre bloques vecinos.

#### 2. Fórmulas
$$s_k = \text{round}\!\left(255 \cdot \frac{\sum_{j=0}^{k} \tilde{h}(j)}{M_{\text{bloque}} N_{\text{bloque}}}\right), \qquad \tilde{h}(j) = \min(h(j), L_{\text{clip}}) + \frac{\text{exceso}}{256}$$

#### 3. Ejemplo numérico sencillo
En un bloque pequeño de 16 píxeles con 4 niveles ($0..3$) y conteos $h = [10, 4, 2, 0]$, si el límite es $L_{\text{clip}} = 6$:
- El exceso en el nivel 0 es $10 - 6 = 4$, que se reparte $+1$ a cada uno de los 4 niveles: $\tilde{h} = [7, 5, 3, 1]$ (sigue sumando 16).
- La pendiente de la CDF baja de $10/16 = 0{,}625$ a $7/16 = 0{,}4375$: se realza el contraste sin explotar el ruido del fondo.

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:106-110`](codigo/EcoBoceto.cpp#L106-L110):
```cpp
if(clahe > 0){
    createCLAHE(clahe / 10.0, Size(8, 8))->apply(gris, ecualizada);
}else{
    gris.copyTo(ecualizada);
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué CLAHE va primero en el boceto y por qué hace `gris.copyTo(ecualizada)` cuando está apagado?
  **R:** Va primero para igualar el contraste en zonas oscuras antes de buscar bordes. Se usa `copyTo` y no `=` porque en OpenCV `=` comparte memoria; si dos etapas compartieran buffer y se reactivara `bilateralFilter`, entrada y salida serían la misma matriz, lo cual OpenCV prohíbe.

---

### Tema 5. Filtro de mediana

#### 1. Teoría
Es un filtro espacial **no lineal** basado en estadísticos de orden (`Ejemplo 5`). Ordena las intensidades de la vecindad $m\times m$ (con $m$ impar) y toma el valor central. A diferencia de un filtro promedio o gaussiano, un píxel extremo aislado (ruido impulsivo o «sal y pimienta») queda en un extremo de la lista ordenada y se descarta completamente **sin difuminar los bordes escalón**.

#### 2. Fórmulas
$$I_{\text{med}}(x, y) = \operatorname{mediana}\!\left\{\, I(x+i, y+j) \mid -\tfrac{m-1}{2} \le i,j \le \tfrac{m-1}{2} \,\right\}$$

#### 3. Ejemplo numérico sencillo
Ventana $3\times 3$ con un pico de ruido impulsivo (`255`) sobre una zona oscura (`20`):
`[20, 21, 19, 20, 255, 22, 18, 20, 21]` → ordenada: `[18, 19, 20, 20, 20, 21, 21, 22, 255]`.
- Media aritmética: $416/9 \approx 46{,}2$ (contaminada por el impulso).
- **Mediana** (5.º elemento): **$20$** (impulso eliminado por completo).

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:113-117`](codigo/EcoBoceto.cpp#L113-L117):
```cpp
if(mediana > 1){
    medianBlur(ecualizada, sinImpulsos, mediana);
}else{
    ecualizada.copyTo(sinImpulsos);
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué debe ir la mediana antes del bilateral y qué pasa en OpenCL si `mediana = 7`?
  **R:** Si un impulso llega al bilateral, este lo ve como un borde fuerte y lo conserva; la mediana lo borra antes. En OpenCV 4.14 solo hay kernel OpenCL de `medianBlur` para $m=3$ y $m=5$; con $m \ge 7$ la T-API hace fallback a CPU y el speedup cae a $1{,}3\times$ (nuestra app lo avisa en pantalla).

---

### Tema 6. Filtro bilateral

#### 1. Teoría
Un suavizado gaussiano clásico mezcla píxeles vecinos según su distancia espacial y emborrona los contornos. El **filtro bilateral** (Tomasi y Manduchi, 1998 [1]) multiplica dos pesos gaussianos: uno **espacial** ($\sigma_s$, qué tan cerca está el vecino) y uno de **rango/intensidad** ($\sigma_c$, qué tan parecido es su gris). Así promedia texturas finas (como poros de piel o grano de pared, con diferencias $< 30$) mientras asigna peso casi nulo a los píxeles del otro lado de un contorno fuerte.

#### 2. Fórmulas
$$I_{\text{bil}}(p) = \frac{1}{W_p}\sum_{q \in \Omega_p} I(q)\,w(p,q), \qquad w(p,q) = \exp\!\left(-\frac{\|p-q\|^2}{2\sigma_s^2}\right)\exp\!\left(-\frac{(I_p - I_q)^2}{2\sigma_c^2}\right)$$
Con $\sigma_s = d/3$ y $\sigma_c = 30$ (`SIGMA_COLOR`), y $W_p = \sum_{q\in\Omega_p} w(p,q)$.

#### 3. Ejemplo numérico sencillo
Con $d = 9 \Rightarrow \sigma_s = 3$ y $\sigma_c = 30$, evaluemos dos vecinos a distancia $\|p-q\| = 1$ de un píxel con $I_p = 100$:
- Vecino en textura similar ($I_q = 110$, $|\Delta I|=10$): $w_{\text{rango}} = e^{-100/1800} = e^{-0{,}0556} \approx 0{,}946$ → **sí se promedia**.
- Vecino cruzando un borde ($I_q = 220$, $|\Delta I|=120$): $w_{\text{rango}} = e^{-14400/1800} = e^{-8} \approx 0{,}000335$ → **peso casi cero, el borde se respeta**.

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:17,121-125`](codigo/EcoBoceto.cpp#L121-L125):
```cpp
const double SIGMA_COLOR = 30;
if(bilateral > 0){
    bilateralFilter(sinImpulsos, suavizada, bilateral, SIGMA_COLOR, bilateral / 3.0);
}else{
    sinImpulsos.copyTo(suavizada);
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Cuál es su complejidad computacional y por qué satura tanto la CPU?
  **R:** Es $O(d^2)$ por píxel y no es separable en dos pasadas 1D como un gaussiano (el peso depende de la intensidad de cada par). Con $d=25$ son $625$ evaluaciones por píxel; además el bilateral de Intel IPP usa 1 solo hilo hasta $1280\times 720$, disparando la CPU a $392{,}8\text{ ms}$ en carga máxima.

---

### Tema 7. Convolución discreta (y correlación en `cv::filter2D`)

#### 1. Teoría
La convolución 2D desliza una máscara (kernel) $h$ de tamaño $k\times k$ sobre cada píxel de la imagen, multiplicando coeficiente a coeficiente y sumando. Matemáticamente la convolución gira el kernel $180^\circ$, mientras que la **correlación cruzada** (`cv::filter2D`) no lo gira. Cuando el kernel es **simétrico** ($h(-u,-v)=h(u,v)$), como nuestro DoG, correlación y convolución son idénticas.

#### 2. Fórmulas
$$(h * I)(x, y) = \sum_{u=-r}^{r}\sum_{v=-r}^{r} h(u, v)\, I(x - u, y - v) \;\overset{h\text{ simétrico}}{=}\; \sum_{u=-r}^{r}\sum_{v=-r}^{r} h(u, v)\, I(x + u, y + v)$$
donde $r = (k-1)/2$. Propiedad clave de linealidad: $(g\,h) * I = g\,(h * I)$.

#### 3. Ejemplo numérico sencillo
Imagen 1D constante $I = [100, 100, 100]$ con kernel simétrico de suma cero $h = [-0{,}5,\ +1{,}0,\ -0{,}5]$:
- Zona plana: $-0{,}5(100) + 1(100) - 0{,}5(100) = 0$.
- Escalón $I = [60, 60, 180, 180]$:
  - En el lado oscuro del borde (`60` junto a `180`): $-0{,}5(60) + 1(60) - 0{,}5(180) = -60$ (**negativo**).
  - En el lado claro del borde (`180` junto a `60`): $-0{,}5(60) + 1(180) - 0{,}5(180) = +60$ (**positivo**).

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:130`](codigo/EcoBoceto.cpp#L130):
```cpp
filter2D(suavizada, respuesta, CV_32F, kernelDoG(kernelPropio, pesoDoG / 10.0));
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué la salida `respuesta` es `CV_32F` y no `CV_8U`?
  **R:** Porque la respuesta DoG tiene valores negativos (precisamente donde dibujamos el lápiz) y decimales; en `CV_8U` todos los negativos se saturarían a `0` y desaparecerían todos los trazos.
- **P:** ¿Por qué al subir $k$ de 11 a 31 la CPU casi no se ralentiza mientras la GPU sí?
  **R:** OpenCV 4.14 (`filter.dispatch.cpp:1244-1245`) cambia en CPU a convolución por **DFT** cuando $k^2 \ge 50$ ($k \ge 9$), mientras en OpenCL hace convolución espacial directa $O(k^2)$.

---

### Tema 8. Distribución gaussiana 2D

#### 1. Teoría
La función gaussiana 2D es isotrópica (simétrica en todas direcciones), suave y decae rápidamente con la distancia al centro. En un radio de $3\sigma$ concentra el $99{,}73\%$ de su masa en cada eje ($99{,}46\%$ en la ventana cuadrada). Normalizarla dividiendo entre la suma discreta de sus coeficientes garantiza que una imagen constante conserve su nivel medio sin oscurecerse ni aclararse.

#### 2. Fórmulas
$$G_\sigma(x, y) = \exp\!\left(-\frac{x^2 + y^2}{2\sigma^2}\right), \qquad \widehat{G}_\sigma(x, y) = \frac{G_\sigma(x, y)}{\sum_{u=-r}^{r}\sum_{v=-r}^{r} G_\sigma(u, v)}$$

#### 3. Ejemplo numérico sencillo
Para $k=3$ ($r=1$) y $\sigma = 1$:
- Centro $(0,0)$: $e^0 = 1{,}000$.
- Cruz $(\pm 1,0),(0,\pm 1)$: $e^{-1/2} \approx 0{,}6065$ (4 veces).
- Esquinas $(\pm 1,\pm 1)$: $e^{-2/2} \approx 0{,}3679$ (4 veces).
- Suma total $= 1 + 4(0{,}6065) + 4(0{,}3679) = 4{,}8976$. Al dividir cada entrada por $4{,}8976$, el kernel suma exactamente $1$.

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:85-90`](codigo/EcoBoceto.cpp#L85-L90):
```cpp
for(int y = -r; y <= r; y++){
    for(int x = -r; x <= r; x++){
        g1.at<double>(y + r, x + r) = exp(-(x * x + y * y) / (2 * sigma1 * sigma1));
        g2.at<double>(y + r, x + r) = exp(-(x * x + y * y) / (2 * sigma2 * sigma2));
    }
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué se calcula `g1` y `g2` en `CV_64F` (`double`) antes de convertir el resultado a `CV_32F`?
  **R:** Para minimizar el error de redondeo en la suma y la resta de las dos gaussianas normalizadas, garantizando $|\sum h| < 10^{-6}$ (verificado en T21).

---

### Tema 9. Construcción matemática del kernel DoG propio

#### 1. Teoría
La **Diferencia de Gaussianas (DoG)** resta una gaussiana ancha $\widehat{G}_{\sigma_2}$ a una gaussiana estrecha $\widehat{G}_{\sigma_1}$. Como filtro pasa-banda, elimina frecuencias muy bajas (zonas planas) y atenúa ruido muy fino. Marr y Hildreth (1980 [2]) demostraron que con razón $\sigma_2/\sigma_1 \approx 1{,}6$, el DoG aproxima con gran precisión al Laplaciano de la Gaussiana (LoG). Al elegir $\sigma_2 = (k-1)/6$, el radio $r = (k-1)/2$ coincide exactamente con $3\sigma_2$, evitando truncamientos bruscos.

#### 2. Fórmulas
$$h = g\left(\frac{G_{\sigma_1}}{\sum G_{\sigma_1}} - \frac{G_{\sigma_2}}{\sum G_{\sigma_2}}\right), \qquad \sigma_2 = \frac{k - 1}{6}, \qquad \sigma_1 = \frac{\sigma_2}{1{,}6}, \qquad \sum_{x,y} h(x, y) = 0$$

#### 3. Ejemplo numérico sencillo
Para $k = 11$ (valor por defecto) y $g = 1{,}0$:
- $r = 5$, $\sigma_2 = \frac{10}{6} = 1{,}667$, $\sigma_1 = \frac{1{,}667}{1{,}6} = 1{,}042$.
- En el centro $(0,0)$ la gaussiana estrecha domina: $h(0,0) > 0$ (pico positivo).
- En un anillo alrededor del centro domina la gaussiana ancha: $h < 0$ (anillo negativo, «sombrero mexicano»).
- Sobre un borde escalón $60 \mid 180$ (T21): $E = -8{,}61$ en el lado oscuro y $+8{,}61$ en el claro.
- Si el usuario cambia `Peso DoG` a `20` ($g = 2{,}0$), la respuesta duplica exactamente: $E' = 2E = -17{,}22$ (T45).

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:80-94`](codigo/EcoBoceto.cpp#L80-L94):
```cpp
Mat ParametrosEco::kernelDoG(int k, double peso){
    k = std::clamp(k, 3, 31) | 1;
    int r = k / 2;
    double sigma2 = (k - 1) / 6.0, sigma1 = sigma2 / RAZON_DOG;
    Mat g1(k, k, CV_64F), g2(k, k, CV_64F);
    for(int y = -r; y <= r; y++){
        for(int x = -r; x <= r; x++){
            g1.at<double>(y + r, x + r) = exp(-(x * x + y * y) / (2 * sigma1 * sigma1));
            g2.at<double>(y + r, x + r) = exp(-(x * x + y * y) / (2 * sigma2 * sigma2));
        }
    }
    Mat h = (g1 / sum(g1)[0] - g2 / sum(g2)[0]) * peso;
    h.convertTo(h, CV_32F);
    return h;
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Qué diferencia hay entre subir $k$ y subir $g$?
  **R:** $k$ cambia la **escala espacial** del borde (trazos más anchos y mayor costo); $g$ no cambia la forma ni la suma cero del kernel, solo escala la ganancia: baja el umbral efectivo a $\tau/g$ y aumenta la pendiente a $50g$.

---

### Tema 10. Extracción de trazos y composición sobre el papel

#### 1. Teoría
En lugar de un umbral binario brusco (`0` o `255`), aplicamos una rampa lineal continua sobre la parte negativa de $E = h_1 * I$ (lado oscuro de cada borde, imitando el grafito). Luego invertimos los trazos para obtener el «papel» ($P = 255 - D_{\text{dil}}$: negro sobre blanco) y multiplicamos por una base $B$ que interpola entre blanco puro ($c=0$) y el color original de la escena ($c=1$).

#### 2. Fórmulas
$$D = \min\!\big(255,\ 50\max(0,\ -gE - \tau)\big) = \min\!\big(255,\ 50g\max(0,\ -E - \tau/g)\big)$$
$$P = 255 - D_{\text{dil}}, \qquad B = c\,I + 255(1 - c), \qquad S = \frac{B \odot P}{255}$$

#### 3. Ejemplo numérico sencillo
Sea $\tau = 1$, $c = 0$ (papel blanco, $B=255$) y un píxel con $E = -2{,}5$:
- Con $g = 1{,}0$: $D = \min(255,\ 50\cdot(2{,}5 - 1)) = 75$ → $P = 255 - 75 = 180$ (trazo gris suave).
- Con $g = 2{,}0$: $D = \min(255,\ 50\cdot(5{,}0 - 1)) = 200$ → $P = 255 - 200 = 55$ (trazo mucho más oscuro).
- Satura a negro ($D=255, P=0$) en $-E \ge (5{,}1 + \tau)/g$: con $g=1, \tau=1$ en $E \le -6{,}1$; con $g=2$ ya en $E \le -3{,}05$.

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:134-137,148-153`](codigo/EcoBoceto.cpp#L134-L153):
```cpp
M negativa;
respuesta.convertTo(negativa, CV_32F, -1.0, -umbralTrazo);
threshold(negativa, negativa, 0, 0, THRESH_TOZERO);
negativa.convertTo(trazos, CV_8U, GANANCIA_TRAZO); // satura a 0..255
// ... tras dilatación:
M papel, papel3, base;
bitwise_not(trazos, papel);
cvtColor(papel, papel3, COLOR_GRAY2BGR);
double c = color / 100.0;
frame.convertTo(base, CV_8UC3, c, 255.0 * (1.0 - c));
multiply(base, papel3, bocetoActual, 1.0 / 255);
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué se multiplica $B \odot P / 255$ en vez de sumar?
  **R:** Porque la multiplicación normalizada actúa como filtro sustractivo (tinta/grafito): donde $P=255$ (sin trazo) conserva el color $B$ intacto; donde $P=0$ (trazo fuerte) oscurece a negro independientemente del color de fondo.

---

### Tema 11. Dilatación morfológica

#### 1. Teoría
En morfología matemática en escala de grises (Haralick et al., 1987 [11]; `Ejemplo 7`), la dilatación con un elemento estructurante $B$ reemplaza cada píxel por el **máximo** dentro de la vecindad $B$. Aplicada sobre `trazos` (donde el trazo es brillante sobre fondo negro, antes del `bitwise_not`), ensancha cada línea proporcionalmente al tamaño $s$ del elemento elíptico: equivale a cambiar la punta del lápiz.

#### 2. Fórmulas
$$(D \oplus B)(x, y) = \max_{(u, v) \in B} D(x - u, y - v)$$

#### 3. Ejemplo numérico sencillo
Línea horizontal de 1 píxel de grosor (`200`) sobre fondo `0`:
- Con `morfologia = 1`: el trazo mide 1 píxel de alto (en T22: 293 px de área).
- Con `morfologia = 3` (elipse $3\times 3$): cada píxel adyacente arriba y abajo ve el máximo `200`, engrosando la línea a 3 px (en T22: 493 px; con $s=5$: 705 px; con $s=7$: 917 px).

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:141-143`](codigo/EcoBoceto.cpp#L141-L143):
```cpp
if(morfologia > 1){
    morphologyEx(trazos, trazos, MORPH_DILATE, getStructuringElement(MORPH_ELLIPSE, Size(morfologia, morfologia)));
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué se dilata `trazos` *antes* de `bitwise_not` y no `papel` después?
  **R:** Porque en `trazos` la tinta son valores altos (`>0`); dilatar (tomar el máximo) ensancha los trazos. Si se aplicara sobre `papel` (trazos oscuros `0` sobre fondo `255`), la dilatación los **borraría** (habría que erosionar).

---

### Tema 12. Composición temporal de estelas

#### 1. Teoría
Cada fotograma se boceta primero y se guarda en un búfer circular (`std::deque`). La salida $O(t)$ es la suma ponderada de $N$ capas espaciadas $\Delta$ fotogramas. Como $\sum w_k = 1$:
- Todo lo **estático** ($S(t) = S(t-k\Delta) = B$) satisface $O(t) = B \sum w_k = B$: el fondo no se oscurece ni cambia.
- Todo lo que **se mueve** aparece en posiciones distintas en cada capa $k$, produciendo $N-1$ copias translúcidas dibujadas.
- Además, promediar $N$ capas reduce la desviación estándar del ruido en un fondo quieto a $\sigma\sqrt{\sum w_k^2}$.

#### 2. Fórmulas
$$O(t) = \sum_{k=0}^{N-1} w_k\, S(t - k\Delta), \qquad w_0 = \alpha, \qquad w_k = \frac{1-\alpha}{N-1}\ (k \ge 1), \qquad \sum_{k=0}^{N-1} w_k = 1$$

#### 3. Ejemplo numérico sencillo
Preset validado: $N = 5$, $\Delta = 2$, $\alpha = 0{,}20$:
- Pesos en régimen permanente: $w_0 = 0{,}20$ y $w_1=w_2=w_3=w_4 = \frac{0{,}80}{4} = 0{,}20$ (5 capas iguales de $1/5$).
- Al arrancar (fotograma $t=2$, solo hay 2 capas disponibles: $t$ y $t-2$): pesos brutos $[0{,}20,\ 0{,}20]$ suman $0{,}40$; al renormalizar dividiendo por $0{,}40$ quedan $[0{,}50,\ 0{,}50]$ (suman 1, sin parpadeo oscuro).
- Reducción de ruido: $\sigma\sqrt{5\cdot(0{,}2)^2} = \sigma/\sqrt{5} \approx 0{,}45\,\sigma$.
- En `EfectoEnMovimientoTest`, un objeto que avanza $16\text{ px/fotograma}$ con $\Delta=2$ deja estelas de $(N-1)\Delta\cdot 16 = 0, 128, 256\text{ px}$ para $N=1,5,9$ (medido: $0, 117, 245\text{ px}$ tras margen de $12\text{ px}$).

#### 4. Fragmento real del proyecto
[`EcoBoceto.cpp:183-193`](codigo/EcoBoceto.cpp#L183-L193):
```cpp
int disponibles = std::min(capas, ((int)buffer.size() - 1) / separacion + 1);
vector<double> w = pesos(disponibles);

M acumulado, salida;
buffer.back().convertTo(acumulado, CV_32FC3, w[0]);
for(int k = 1; k < disponibles; k++){
    const M &capa = buffer[buffer.size() - 1 - k * separacion];
    addWeighted(acumulado, 1.0, capa, w[k], 0.0, acumulado, CV_32F);
}
acumulado.convertTo(salida, CV_8UC3);
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué primero el boceto y luego el eco, y no al revés?
  **R:** Si se hace el eco primero, cada copia translúcida tiene contraste reducido por $w_k$, así que su respuesta DoG cae por debajo del umbral $\tau$ y las estelas casi desaparecen (T23 mide oscuridad $30{,}6$ frente a $12{,}1$).

---

### Tema 13. `cv::Mat` y `cv::UMat` (T-API de OpenCV)

#### 1. Teoría
- **`cv::Mat`** almacena los píxeles en la RAM del proceso y sus funciones se ejecutan de forma **síncrona** en la CPU (usando IPP/TBB).
- **`cv::UMat`** (*Unified Matrix*, API Transparente o T-API) almacena los datos en un búfer OpenCL (VRAM en una GPU discreta; memoria compartida en un SoC). Al llamar a `cvtColor`, `bilateralFilter`, `filter2D`, etc. con `UMat`, OpenCV **encola un kernel OpenCL** si `ocl::useOpenCL()` está activo y existe implementación OpenCL para esa función; de lo contrario hace *fallback* silencioso a CPU sobre el mismo `UMat`.
- Con la plantilla `template<class M> class EcoBocetoT`, compilamos exactamente el mismo código dos veces (`EcoBoceto = EcoBocetoT<Mat>` y `EcoBocetoOCL = EcoBocetoT<UMat>`).

#### 2. Fórmulas (modelo de costos)
$$T_{\text{CPU}} = T_{\text{núcleo,CPU}}, \qquad T_{\text{OpenCL}} = T_{\text{subida (RAM}\to\text{VRAM)}} + T_{\text{núcleo,GPU}} + T_{\text{bajada (VRAM}\to\text{RAM)}}$$

#### 3. Ejemplo numérico sencillo
A $1280\times 720$ por defecto ($k=11, d=9$) en la RTX 3060 (Tabla 5 del informe):
- $T_{\text{subida}} = 0{,}58\text{ ms}$, $T_{\text{núcleo}} = 1{,}91\text{ ms}$, $T_{\text{bajada}} = 0{,}49\text{ ms}$ → $T_{\text{total}} = 2{,}99\text{ ms}$.
- Las transferencias representan $(0{,}58+0{,}49)/2{,}99 = 35{,}8\%$ del tiempo total.

#### 4. Fragmento real del proyecto
[`EcoBoceto.hpp:50-51,71-72`](codigo/EcoBoceto.hpp#L50-L51) y [`EcoBoceto.cpp:215-216`](codigo/EcoBoceto.cpp#L215-L216):
```cpp
template<class M> // M = Mat (pipeline CPU) o UMat (pipeline OpenCL)
class EcoBocetoT : public ParametrosEco{ ... };
using EcoBoceto = EcoBocetoT<Mat>;     // pipeline CPU
using EcoBocetoOCL = EcoBocetoT<UMat>; // pipeline GPU (T-API)
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué en `Principal.cpp` y `Rendimiento.cpp` usamos `copyTo` y no `getUMat(ACCESS_READ)` como el tutorial?
  **R:** Porque `getUMat` oculta cuándo ocurre la copia RAM→VRAM; con `copyTo` explícito más `ocl::finish()` podemos medir exactamente subida, núcleo y bajada por separado.

---

### Tema 14. OpenCL, ejecución asíncrona y sincronización (`cv::ocl::finish()`)

#### 1. Teoría
OpenCL (Stone et al., 2010 [4]) envía comandos a una cola en el dispositivo. Las llamadas de OpenCV sobre `UMat` **vuelven inmediatamente** al hilo de la CPU tras encolar el kernel, antes de que la GPU termine el cálculo. Si cronometras sin sincronizar, mides microsegundos de encolado en vez del procesamiento real. `cv::ocl::finish()` bloquea la CPU hasta vaciar toda la cola OpenCL. Además:
- El primer fotograma compila los programas OpenCL en tiempo de ejecución (JIT, $874\text{–}924\text{ ms}$ en frío); por eso se descarta el calentamiento.
- El indicador `ocl::setUseOpenCL(...)` es **por hilo** (*thread-local*): en Android debe fijarse dentro del hilo de la cámara (`onCameraFrame`).
- En Android 12+ una app solo puede cargar `libOpenCL.so` si la declara con `<uses-native-library android:required="false"/>` en `AndroidManifest.xml`.

#### 2. Fórmulas (ley de Amdahl aplicada a transferencias)
$$S_{\text{total}} = \frac{T_{\text{CPU}}}{T_{\text{transferencias}} + T_{\text{núcleo,GPU}}} \le \frac{T_{\text{CPU}}}{T_{\text{transferencias}}}$$

#### 3. Ejemplo numérico sencillo
A $1280\times 720$ por defecto, $T_{\text{CPU, sin IPP}} = 25{,}73\text{ ms}$ y $T_{\text{transferencias}} = 0{,}58 + 0{,}49 = 1{,}07\text{ ms}$:
- Incluso si el núcleo GPU tardara $0\text{ ms}$, el speedup total no podría pasar de $25{,}73 / 1{,}07 \approx 24{,}0\times$.
- El speedup real medido es $25{,}73 / 2{,}99 = 8{,}6\times$.

#### 4. Fragmento real del proyecto
[`Rendimiento.cpp:84-103`](codigo/Rendimiento.cpp#L84-L103) y [`ProcesadorAndroid.cpp:141,156`](codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L141):
```cpp
auto t0 = Reloj::now();
if constexpr(gpu){ fotograma.copyTo(entrada); ocl::finish(); }
auto t1 = Reloj::now();
resultado = eco.procesar(entrada);
if constexpr(gpu){ ocl::finish(); }
auto t2 = Reloj::now();
if constexpr(gpu){ resultado.copyTo(salida); }
auto t3 = Reloj::now();
```

#### 5. Preguntas de sustentación
- **P:** En el Samsung Galaxy A56 existe `libOpenCL.so` y la declaramos en el manifiesto; ¿por qué corrió en CPU?
  **R:** El OpenCV Android del APK estable se compiló sin OpenCL. Con `WITH_OPENCL=ON`, la variante experimental sí accede al runtime de Samsung. La Xclipse 540 (OpenCL 3.0) devolvió 256/256 sumas correctas. CPU es el inicio y OpenCL se selecciona manualmente.

---

### Tema 15. Benchmarking riguroso CPU vs. GPU

#### 1. Teoría
Para demostrar honestamente que OpenCL acelera sin inflar cifras:
1. **Mismas entradas** precargadas en RAM para los 3 pipelines (`CPU con IPP`, `CPU sin IPP`, `OpenCL`).
2. **Calentamiento descartado:** $\max(30\text{ fotogramas}, \text{capacidad del búfer}, 1\text{ s})$ para compilar JIT, llenar el búfer y llevar la GPU al estado P0.
3. **Referencia justa:** en nuestro equipo, el bilateral de Intel IPP usa 1 solo hilo hasta 720p y resulta más lento que CPU sin IPP; calculamos el speedup contra la **CPU más rápida** (evitando inflar un $13{,}7\times$ a un engañoso $86\times$).
4. **Dos FPS distintos:** *FPS de procesamiento* ($1000/\text{tiempo del pipeline}$) vs. *FPS de presentación* (bucle completo incluyendo pantalla/vsync).
5. **Verificación de equivalencia:** MAE, PSNR y diferencia máxima por etapa (`compararPipelines`).

#### 2. Fórmulas
$$S = \frac{\min(T_{\text{CPU,IPP}}, T_{\text{CPU,sin IPP}})}{T_{\text{OpenCL}}}, \qquad \text{MAE} = \frac{1}{N_{\text{val}}}\sum |A_i - B_i|, \qquad \text{PSNR} = 10\log_{10}\!\left(\frac{255^2}{\text{MSE}}\right)$$

#### 3. Ejemplo numérico sencillo
A $640\times 480$, carga máxima ($k=31, d=25$, Tabla 5):
- CPU IPP: $137{,}06\text{ ms}$; CPU sin IPP: $26{,}48\text{ ms}$; OpenCL: $1{,}89\text{ ms}$.
- Speedup honesto: $26{,}48 / 1{,}89 = \mathbf{14{,}0\times}$ (contra IPP habría dado $72{,}5\times$, cifra artificial).
- A ritmo de cámara (30 FPS, $33{,}3\text{ ms}$ de periodo): OpenCL da $8{,}83\text{ ms}$ frente a $8{,}98\text{ ms}$ CPU ($1{,}0\times$) porque entre fotogramas la GPU duerme en estado P8 ($210\text{ MHz}$, PCIe gen1).

#### 4. Fragmento real del proyecto
[`Rendimiento.cpp:110-140,193-196`](codigo/Rendimiento.cpp#L110-L140):
```cpp
calentamiento = max(calentamiento, eco.capacidadBuffer());
for(; calentados < calentamiento || ms(inicioCalentamiento, Reloj::now()) < CALENTAMIENTO_SEGUNDOS * 1000; calentados++){
    auto t = procesarUno(fotogramas[calentados % fotogramas.size()]);
    if(calentados == 0) m.primerFotograma = t[0] + t[1] + t[2];
}
// ...
e.mae = sumaAbs / valores;
double mse = sumaCuadrados / valores;
e.psnr = mse == 0 ? numeric_limits<double>::infinity() : 10 * log10(255.0 * 255.0 / mse);
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué el modo OpenCL usa 168 MB más de RAM pico en escritorio (272 frente a 104 MB)?
  **R:** Medimos que solo inicializar el contexto OpenCL (runtime + cola) eleva la RAM del proceso de $127{,}3$ a $321{,}5\text{ MB}$ antes de procesar el primer fotograma; el incremento viene del runtime OpenCL y no de las imágenes (además de 146 MB de VRAM).

---

### Tema 16. Transformaciones geométricas afines y visualización 3D con VTK (`cv::viz`)

#### 1. Teoría
Cada cara del prisma 3D tiene su sistema local $(x,y,z)$ (con $z$ hacia adentro del prisma) ubicado en el espacio del objeto mediante una transformación rígida $[R\mid t]$ (`cv::Affine3d`). El objeto entero gira en el mundo alrededor del eje vertical $Y$ con ángulo $\theta(t) = (\theta + \omega\,\Delta t) \bmod 360^\circ$ (independiente de los FPS). Los píxeles $(u,v)$ de la imagen 2D se mapean a coordenadas normalizadas de textura $(s,t) \in [0,1]^2$ en los vértices de cada cara, y OpenGL/VTK interpola con corrección de perspectiva $(s/Z, t/Z, 1/Z)$.

#### 2. Fórmulas
$$R_y(\theta) = \begin{bmatrix}\cos\theta & 0 & \sin\theta \\ 0 & 1 & 0 \\ -\sin\theta & 0 & \cos\theta\end{bmatrix}, \qquad s = \frac{u + 0{,}5}{W}, \quad t = \frac{v + 0{,}5}{H}$$
$$P_{\text{local}}(s, t) = \big((s - 0{,}5)w_{\text{cara}},\ (t - 0{,}5)h_{\text{cara}},\ 0\big)^T, \qquad P_{\text{mundo}} = R_y(\theta)\big(R_{\text{cara}} P_{\text{local}} + t_{\text{cara}}\big)$$

#### 3. Ejemplo numérico sencillo
Plano de alto $h = 3{,}0$ para vídeo $640\times 480$ ($w = 3{,}0 \cdot 640/480 = 4{,}0$):
- Píxel central $(u, v) = (319{,}5, 239{,}5) \Rightarrow (s, t) = (0{,}5, 0{,}5) \Rightarrow P_{\text{local}} = (0, 0, 0)$.
- Esquina superior derecha $(s, t) = (1, 0) \Rightarrow P_{\text{local}} = (+2{,}0, -1{,}5, 0)$.
- Girada $\theta = 90^\circ$ alrededor de $Y$: $R_y(90^\circ)(2{,}0, -1{,}5, 0)^T = (0, -1{,}5, -2{,}0)^T$.

#### 4. Fragmento real del proyecto
[`Vista3D.cpp:41-47,69-74,176-186`](codigo/Vista3D.cpp#L41-L74):
```cpp
Vec2d coordTextura(Point2d pixel, Size imagen){
    return Vec2d((pixel.x + 0.5) / imagen.width, (pixel.y + 0.5) / imagen.height);
}
Affine3d poseObjeto(double anguloGrados){
    double a = anguloGrados * CV_PI / 180, c = cos(a), s = sin(a);
    return Affine3d(Matx33d(c, 0, s, 0, 1, 0, -s, 0, c), Vec3d(0, 0, 0));
}
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué en este portátil el prisma con OpenCL pasa de 25,5 FPS a 71,9 FPS al lanzar con NVIDIA PRIME?
  **R:** En Optimus por defecto, OpenGL (VTK) dibuja en la Intel integrada y la NVIDIA solo recibe ráfagas cortas de OpenCL, bajando a P5/P8 (el pipeline sube de $2{,}1$ a $13{,}3\text{ ms}$). Con PRIME, la NVIDIA procesa **y** dibuja en P0 constante.

---

### Tema 17. Android nativo, JNI y cámara en tiempo real

#### 1. Teoría
JNI (*Java Native Interface*) permite que Java llame directamente a funciones C++ compiladas en `libestelas.so` (ARM64 para el teléfono, x86_64 para el emulador). Para evitar copiar millones de bytes por fotograma, Java pasa la dirección nativa de cada `cv::Mat` (`Mat.getNativeObjAddr()` como `jlong`) y un arreglo `int[17]` de parámetros; C++ procesa sobre esa memoria y devuelve un `double[7]` con los tiempos.
- `JavaCamera2View` (Camera2) entrega los fotogramas en su **propio hilo** (`onCameraFrame`), sin bloquear la interfaz.
- `Procesador` sincroniza con `synchronized` los métodos de instancia para que `close()` (hilo UI) nunca destruya el objeto C++ mientras el hilo de cámara procesa un fotograma.
- En Eco Boceto 1.3: cambiar de cámara detiene la vista (`disableView()`), renueva `Procesador` (historial limpio, sin mezclar estelas), aplica `setCameraIndex(CAMERA_ID_FRONT/BACK)` y en cámara frontal invierte horizontalmente con `Core.flip(rgba, rgba, 1)` antes de procesar.

#### 2. Fórmulas (métricas en Android)
$$\text{CPU}_{\text{1 núcleo}}(\%) = 100 \cdot \frac{\Delta t_{\text{CPU, proceso}}}{\Delta t_{\text{real}}}, \qquad \text{CPU}_{\text{total}}(\%) = \frac{\text{CPU}_{\text{1 núcleo}}}{\text{núcleos}}, \qquad \text{Costo JNI} = T_{\text{JNI}} - T_{\text{nativo}}$$

#### 3. Ejemplo numérico sencillo
En el Galaxy A56 (8 núcleos, registro 1.2 de 13,4 min):
- En 1 segundo real ($1000\text{ ms}$), el proceso consumió $2640\text{ ms}$ de tiempo de CPU sumando sus hilos:
  $\text{CPU}_{\text{1 núcleo}} = 264\%$, $\text{CPU}_{\text{total}} = 264/8 = 33\%$ aproximado.
- En el emulador: mediana JNI $28{,}04\text{ ms}$ menos nativo $28{,}00\text{ ms} \Rightarrow$ cruce JNI $< 0{,}1\text{ ms}$.

#### 4. Fragmento real del proyecto
[`Procesador.java:37-39`](codigo/android/app/src/main/java/ups/giiata/estelas/Procesador.java#L37-L39) y [`native-lib.cpp:78-94`](codigo/android/app/src/main/cpp/native-lib.cpp#L78-L94):
```java
// Procesador.java
public synchronized double[] procesar(Mat rgba, Mat salida, int[] parametros) {
    return procesar(activo(), rgba.getNativeObjAddr(), salida.getNativeObjAddr(), parametros);
}
```
```cpp
// native-lib.cpp
env->GetIntArrayRegion(parametros, 0, N_PARAMETROS, v.data());
p.fijarParametros(v);
p.procesar(mat(rgba), mat(salida));
```

#### 5. Preguntas de sustentación
- **P:** ¿Por qué enlazan `find_package(OpenCV REQUIRED COMPONENTS opencv_java)` en lugar de `find_package(OpenCV)` como el tutorial?
  **R:** Porque `OpenCVLoader.initLocal()` ya carga `libopencv_java4.so`; enlazar módulos estáticos crearía dos copias de OpenCV en el mismo proceso, cada una con su propio estado OpenCL.

---

### Tema 18. Arquitectura global del proyecto

#### 1. Teoría
El diseño separa estrictamente el **núcleo algorítmico puro** (sin ventanas, sin Android, sin JNI) de las **dos plataformas cliente** (escritorio Linux y Android). Así, cualquier mejora en `EcoBoceto.cpp` (como el peso `g` del kernel DoG en la Etapa 5) se compila automáticamente tanto en `vision.bin` como en `libestelas.so` sin duplicar una sola línea del algoritmo.

#### 2. Diagrama de capas y flujo de datos
```text
             ┌────────────────────────────────────────────────────┐
             │           NÚCLEO COMPARTIDO (C++17)                │
             │  EcoBoceto.hpp/.cpp  (EcoBocetoT<Mat | UMat>)      │
             │  Rendimiento.hpp/.cpp (medición, MAE/PSNR, OCL)    │
             │  Utilidades.hpp/.cpp  (modo legado siluetas)       │
             └──────────────┬────────────────────────┬────────────┘
                            │                        │
      ┌─────────────────────▼───────┐      ┌─────────▼────────────────────────┐
      │   ESCRITORIO (Linux C++)    │      │      ANDROID (NDK + JNI)         │
      │  Principal.cpp (CLI, GUI)   │      │  ProcesadorAndroid.hpp/.cpp      │
      │  Vista3D.hpp/.cpp (cv::viz) │      │  native-lib.cpp (JNI seguro)     │
      │  tests/Pruebas.cpp (45/45)  │      │  Procesador.java / VistaCamara   │
      └─────────────────────────────┘      │  MainActivity.java (UI + 1.3)    │
                                           │  androidTest/ (31/31 emulador)   │
                                           └──────────────────────────────────┘
```

#### 3. Ejemplo numérico de validación cruzada
- **Escritorio:** 45/45 pruebas (T01–T16 siluetas, T17–T25 eco/DoG, T26–T31 dual CPU/OpenCL, T32–T39 VTK/pinhole, T40–T44 `ProcesadorAndroid` en escritorio, T45 peso DoG `g`).
- **Android (emulador):** 31/31 pruebas (`ProcesadorTest` 9, `CicloDeVidaTest` 2, `InterfazTest` 11, `EfectoEnMovimientoTest` 1, `CambioDeCamaraTest` 8).
- **Teléfono físico (Galaxy A56, CPU):** 1.2 ($29{,}7\text{ FPS}$, $21{,}0\text{ ms}$, $13{,}4\text{ min}$, térmico máx. «leve»); 1.3 inicial ($29{,}4/23{,}8\text{ FPS}$, 10 cambios sin fuga PSS); 1.3 final horizontal ($24{,}1/23{,}8\text{ FPS}$, 4 cambios manuales sin recuperación falsa).
- **Teléfono físico, variante experimental:** OpenCL ganó los dos casos de bilateral 25 (hasta 2,36× a 1280×720) y CPU los otros seis. La mediana 7 vuelve a CPU. MAE 0,000728–0,001282, PSNR 75,01–77,73 dB. Los 4096 MB de memoria global de la API corresponden a una GPU integrada con memoria compartida. §9.8 distingue FPS de procesamiento y presentación. [Datos y reproducción](evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md).

#### 4. Fragmento real del proyecto
[`android/app/src/main/cpp/CMakeLists.txt:14-21`](codigo/android/app/src/main/cpp/CMakeLists.txt#L14-L21):
```cmake
get_filename_component(NUCLEO ${CMAKE_CURRENT_SOURCE_DIR}/../../../../.. REALPATH)
add_library(${CMAKE_PROJECT_NAME} SHARED
        native-lib.cpp
        ProcesadorAndroid.cpp
        ${NUCLEO}/EcoBoceto.cpp
        ${NUCLEO}/Rendimiento.cpp
        ${NUCLEO}/Utilidades.cpp)
```

#### 5. Preguntas de sustentación
- **P:** ¿Cómo pruebas la capa nativa de Android sin tener que arrancar el emulador cada vez?
  **R:** `ProcesadorAndroid` no importa `<jni.h>` ni `<android/log.h>`; `CMakeLists.txt` de escritorio lo compila dentro de `pruebas.bin` y lo valida con T40–T45 (incluso bajo ASan + UBSan y con OpenCL real en la RTX 3060 en T42).
