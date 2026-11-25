# Arquitectura e implementación

## 5. Arquitectura de la solución

![Arquitectura de la solución](../../figuras/etapa6_fig01_arquitectura.png)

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

