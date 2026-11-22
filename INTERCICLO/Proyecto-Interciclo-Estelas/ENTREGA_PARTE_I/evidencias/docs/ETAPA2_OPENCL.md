# Etapa 2: pipeline dual CPU / OpenCL y benchmark

> Volver al [README](../../codigo/README.md) · Fundamento: [FUNDAMENTO_TECNICO.md](FUNDAMENTO_TECNICO.md) (sección A.6) · Pruebas: [PRUEBAS.md](PRUEBAS.md) · Correspondencia: [CORRESPONDENCIA_CLASE.md](CORRESPONDENCIA_CLASE.md)

Proyecto integrador, Parte I · Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev. Rama `feat/integrador-etapa2-opencl-benchmark`, 21 de noviembre de 2026.

Todas las cifras de este informe salen de ejecuciones reales en el equipo de la sección 2. Los archivos originales están en [`resultados/etapa2/`](../resultados/etapa2).

## Resumen

- **El efecto corre de verdad en la GPU.** Con los valores por defecto, las nueve etapas del pipeline tienen versión OpenCL (RTX 3060 Laptop, OpenCL 3.0 CUDA). OpenCV compiló un programa OpenCL por cada función que se usa, y mientras se mide la CPU la GPU queda en reposo (sección 5).
- **Speedup justo**, contra la CPU más rápida, con fotogramas seguidos y con las transferencias incluidas:
  - **6,7×** a 640×480, **8,6×** a 1280×720 y **9,5×** a 1920×1080;
  - **13,7–14,0×** con la carga máxima (k = 31, d = 25).

  Contra OpenCV por defecto sería de 11× a 22× con los parámetros por defecto, y hasta 95× con d = 25, pero esas cifras están infladas por el bilateral de IPP, que corre en un solo hilo (sección 6.1).
- **FPS del pipeline a 1280×720:** 16 en la CPU por defecto, 38 en la CPU sin IPP y **326** en OpenCL.
- **VRAM frente a RAM:** la etapa de eco solo mueve memoria. Alcanza 24 GB/s en la CPU y **135 GB/s** en la GPU a 1280×720, unas 5,7 veces más.
- **Memoria de la aplicación:** el modo CPU usa 104 MB de RAM y 0 MB de VRAM; el modo OpenCL, 272 MB de RAM (por el runtime de NVIDIA) y 146 MB de VRAM.
- **Equivalencia:** el eco solo es idéntico bit a bit. Con boceto y los valores por defecto, MAE de 0,011 a 0,018 niveles y PSNR de 64 a 67 dB.
- **Donde OpenCL casi no gana:**
  - la mediana con ventana ≥ 7, que no tiene versión OpenCL: 1,2–1,3×;
  - el eco sin boceto, donde pesan las transferencias: 1,5–2,5×;
  - la aplicación al ritmo de una cámara de 30 FPS: el driver baja la GPU a P5/P8 y PCIe gen1/gen2, y queda en 1,0–1,9×.

  Las causas están medidas en las secciones 4.3 y 4.6.


## 1. Qué se implementó

El mismo efecto de la Etapa 1 (eco temporal con boceto: CLAHE, mediana, bilateral, kernel DoG propio y dilatación) corre ahora por dos caminos funcionalmente iguales: CPU con `cv::Mat` y GPU con `cv::UMat` y la T-API (`cv::ocl::setUseOpenCL(true)`). El filtro DoG, los cuatro filtros, el modo siluetas y las 25 pruebas anteriores no cambiaron.

| Archivo | Cambio |
|---|---|
| `EcoBoceto.hpp/.cpp` | `bocetar()` y `procesar()` pasan a la plantilla `EcoBocetoT<M>`, compilada con `M = Mat` (`EcoBoceto`, CPU) y `M = UMat` (`EcoBocetoOCL`, OpenCL). Los parámetros viven en `ParametrosEco`, compartido por los dos. Perfil opcional por etapa (`perfilar`, `marcar()`). Ninguna operación del algoritmo cambió |
| `Rendimiento.hpp/.cpp` (nuevo) | `medirPipeline` (subida, núcleo y bajada con `std::chrono` y `cv::ocl::finish()`, calentamiento, perfil, ritmo de cámara), `compararPipelines` (diferencia máxima, MAE, PSNR y por etapa), `consultarGPU` (`nvidia-smi`), `memoriaRAMMB` (`/proc/self/status`), `describirOpenCL` y `ejecutarBenchmark` (barrido → CSV y Markdown) |
| `Principal.cpp` | Barritas `OpenCL` e `IPP`; tiempos, RAM, CPU, GPU y VRAM en pantalla; tecla `b` (comparación controlada); opciones `--opencl`, `--benchmark` y `--medidos`; resumen de rendimiento y memoria al salir; OpenCL se activa solo cuando se elige |
| `tests/Pruebas.cpp` | T26–T31 (sección D de [PRUEBAS.md](PRUEBAS.md)) |
| `CMakeLists.txt` | `Rendimiento.cpp` en los dos ejecutables; 31 pruebas en CTest |
| `docs/graficas_etapa2.py` (nuevo) | Gráficas de `resultados/etapa2/` a partir de los CSV y registros |

## 2. Equipo y software

| Componente | Valor (medido el 21 de noviembre de 2026, [`entorno.txt`](../resultados/etapa2/entorno.txt)) |
|---|---|
| CPU | Intel Core i7-11370H: 4 núcleos y 8 hilos, hasta 4,8 GHz; L2 de 1,25 MB por núcleo (5 MiB); L3 de 12 MiB |
| RAM | 23 GiB |
| GPU | NVIDIA GeForce RTX 3060 Laptop GPU: 6 GB, 30 unidades de cómputo, reloj SM hasta 2100 MHz, memoria a 7001 MHz |
| Enlace CPU–GPU | PCIe 4.0 con **4 carriles activos** (la GPU admite 16): 16 GT/s × 128/130 / 8 × 4 = **7,88 GB/s teóricos por sentido** |
| Driver y OpenCL | NVIDIA 620.70.06; una sola plataforma OpenCL (NVIDIA CUDA), OpenCL 3.0 |
| Sistema | CachyOS, kernel 7.3.3-1-cachyos; gobernador `powersave` con preferencia `performance`; cargador conectado |
| Compilación | GCC 16.2.1, CMake 4.4.5, `-O3` (Release) |
| OpenCV | 4.14.0, compilado según el tutorial: TBB 2023.1 (8 hilos), IPP 2026.0.0, CUDA 13.4, OpenCL y VTK 9.7.1. Compatibilidad: 5.0.0 del sistema |
| Activar OpenCL (benchmark) | 174–274 ms; la RAM del proceso sube 191–194 MB y la VRAM del proceso queda en 112 MB (solo el contexto) |


## 3. Método

Las fórmulas y la justificación están en [FUNDAMENTO_TECNICO.md, sección A.6](FUNDAMENTO_TECNICO.md). En resumen:

- **Qué se cronometra.** CPU: `procesar(I)`. OpenCL: subida (`copyTo` a `UMat` + `finish`), núcleo (`procesar` + `finish`) y bajada (`copyTo` a `Mat`, bloqueante). Sin `cv::ocl::finish()` el reloj mediría el tiempo de encolar los kernels, no el de ejecutarlos.
- **Mismos datos.** 40 fotogramas distintos de `vtest.avi` (vídeo de muestra de OpenCV: cámara fija y peatones) se cargan en RAM antes de medir y se reescalan a cada resolución. Los tres pipelines reciben exactamente esos fotogramas y los mismos parámetros, filtros, pesos y kernels. La lectura del vídeo no entra en el tiempo.
- **Tres pipelines.** CPU con OpenCV por defecto (que usa IPP de Intel), CPU sin IPP y OpenCL. El speedup se calcula contra la **CPU más rápida** de las dos (sección 6.1).
- **Calentamiento y JIT.** Antes de medir se descartan max(30 fotogramas, capacidad del búfer del eco, 1 s de carga continua). El primer fotograma de cada configuración se informa aparte: incluye la compilación JIT de los kernels OpenCL nuevos (cada tamaño de kernel DoG es un programa OpenCL distinto). La primera corrida empezó con la caché de OpenCL vacía; la segunda, con la caché llena.
- **Estadística.** 100 fotogramas medidos por pipeline y configuración. Se informa la mediana (robusta a interrupciones del sistema), el percentil 95 y la media (para los FPS = 1000 / media).
- **Estado de la GPU.** Al terminar cada medición se registra el estado de energía, el reloj SM y la generación PCIe (`nvidia-smi`). Durante la primera corrida, un monitor de `nvidia-smi` guardó el uso de la GPU cada 200 ms.
- **Equivalencia.** Después de medir, CPU y OpenCL procesan los mismos 30 fotogramas desde el primero y se comparan: diferencia máxima, MAE, PSNR, porcentaje de valores con diferencia > 2 y diferencia máxima en cada etapa.
- **Ritmo de cámara.** Una configuración repite los valores por defecto con un fotograma cada 33,3 ms, como en la aplicación con una cámara de 30 FPS. Las demás procesan fotogramas seguidos (rendimiento sostenido).
- **Memoria de cada modo.** La aplicación se ejecuta en procesos separados (CPU, CPU sin IPP y OpenCL) sobre los 795 fotogramas de `vtest.avi`; al salir informa su RAM pico (VmHWM) y su VRAM (`nvidia-smi`). En el benchmark, en cambio, un mismo proceso mide los tres pipelines, así que su RAM no separa los modos.

Configuraciones (23): a 640×480 y a 1280×720, los valores por defecto (k = 11, d = 9), k = 5, 21 y 31, d = 5, 15 y 25, carga máxima (k = 31, d = 25), mediana 7 (sin versión OpenCL), solo eco (sin boceto) y los valores por defecto a ritmo de cámara; además, los valores por defecto a 1920×1080.

## 4. Resultados

Tablas completas, 23 configuraciones × 3 pipelines: [`benchmark/benchmark.md`](../resultados/etapa2/benchmark/benchmark.md) (primera corrida, con la caché de OpenCV vacía) y [`benchmark_repeticion/benchmark.md`](../resultados/etapa2/benchmark_repeticion/benchmark.md) (segunda corrida). También están en CSV (`benchmark.csv`, `perfil_etapas.csv`). Aquí se citan los de la primera corrida.

### 4.1 Tiempos y speedup

Medianas en ms por fotograma. S = T_CPU más rápida / T_OpenCL.

| Resolución | Configuración | CPU con IPP | CPU sin IPP | OpenCL: subida + núcleo + bajada = total | FPS mejor CPU → OpenCL | S núcleo | S total | S total vs CPU por defecto | GPU al medir |
|---|---|---|---|---|---|---|---|---|---|
| 640×480 | por defecto (k = 11, d = 9) | 22,17 | 9,56 | 0,23 + 0,97 + 0,21 = **1,43** | 103 → 679 | 9,9× | **6,7×** | 15,5× | P0 2010 MHz PCIe gen4 |
| 640×480 | carga máxima (k = 31, d = 25) | 137,06 | 26,48 | 0,23 + 1,44 + 0,22 = **1,89** | 37 → 515 | 18,4× | **14,0×** | 72,6× | P0 1905 MHz PCIe gen4 |
| 640×480 | solo eco (sin boceto) | 1,21 | 1,20 | 0,23 + 0,34 + 0,22 = **0,78** | 816 → 1252 | 3,6× | **1,5×** | 1,5× | P0 1995 MHz PCIe gen4 |
| 640×480 | mediana 7 (sin versión OpenCL) | 28,94 | 16,90 | 0,75 + 12,10 + 0,64 = **13,52** | 59 → 72 | 1,4× | **1,3×** | 2,1× | P5 442 MHz PCIe gen2 |
| 640×480 | por defecto, a ritmo de cámara (30 FPS) | 21,36 | 8,98 | 1,44 + 6,18 + 1,20 = **8,83** | 111 → 110 | 1,5× | **1,0×** | 2,4× | P8 210 MHz PCIe gen1 |
| 1280×720 | por defecto (k = 11, d = 9) | 64,21 | 25,73 | 0,58 + 1,91 + 0,49 = **2,99** | 38 → 326 | 13,4× | **8,6×** | 21,5× | P0 1995 MHz PCIe gen4 |
| 1280×720 | carga máxima (k = 31, d = 25) | 392,84 | 62,53 | 0,58 + 3,48 + 0,49 = **4,56** | 16 → 215 | 18,0× | **13,7×** | 86,1× | P0 1822 MHz PCIe gen4 |
| 1280×720 | solo eco (sin boceto) | 5,25 | 5,19 | 0,58 + 0,98 + 0,49 = **2,05** | 183 → 483 | 5,3× | **2,5×** | 2,6× | P0 1995 MHz PCIe gen4 |
| 1280×720 | mediana 7 (sin versión OpenCL) | 84,84 | 48,98 | 2,07 + 36,59 + 1,74 = **40,41** | 20 → 24 | 1,3× | **1,2×** | 2,1× | P5 525 MHz PCIe gen2 |
| 1280×720 | por defecto, a ritmo de cámara (30 FPS) | 62,94 | 25,39 | 2,09 + 9,63 + 1,74 = **13,47** | 39 → 67 | 2,6× | **1,9×** | 4,7× | P5 547 MHz PCIe gen2 |
| 1920×1080 | por defecto (k = 11, d = 9) | 71,08 | 58,90 | 1,26 + 3,92 + 1,06 = **6,22** | 17 → 159 | 15,0× | **9,5×** | 11,4× | P0 1980 MHz PCIe gen4 |

- **El speedup total siempre es menor que el del núcleo**, porque las transferencias no se aceleran: suman 0,44 ms de 1,43 a 640×480 (31 %) y 1,07 ms de 2,99 a 1280×720 (36 %). Por Amdahl, contra la CPU sin IPP a 1280×720 el speedup total no podría pasar de 25,73 / 1,07 = 24×, aunque el núcleo fuera instantáneo.
- **A 1920×1080 la ventaja de IPP casi desaparece** (71 contra 59 ms): ahí IPP usa 3 hilos, como predice su fórmula.
- **El percentil 95 del total OpenCL queda cerca de la mediana:** 1,74 ms a 640×480, 3,45 a 1280×720 y 7,01 a 1920×1080. No hay picos que rompan el tiempo real.

![FPS por resolución](../../figuras/etapa2_grafica_fps_por_resolucion.png)

### 4.2 Carga dinámica: kernel DoG y bilateral

![ms por fotograma al subir el kernel y el bilateral](../../figuras/etapa2_grafica_carga_kernel_bilateral.png)

- **Kernel DoG**, de k = 5 a k = 31 a 1280×720: OpenCL pasa de 2,94 a 3,72 ms. Su convolución es directa y crece con k², pero la GPU la absorbe. La CPU sin IPP pasa de 18,1 a 28,8 ms y casi no crece desde k = 9, porque ahí OpenCV cambia la convolución directa por la DFT, cuyo costo no depende de k.
- **Bilateral**, de d = 5 a d = 25: OpenCL pasa de 2,95 a 4,21 ms, la CPU sin IPP de 23,4 a 61,4 ms y la CPU con IPP de 28,4 a 398,7 ms.
- **Saturar la carga es justo lo que agranda la ventaja de la GPU**, que es lo que pide la guía con las barritas de carga dinámica.

### 4.3 Dónde se va el tiempo: perfil por etapa (1280×720, valores por defecto)

Ms por fotograma, esperando a la GPU al final de cada etapa.

| Etapa | CPU con IPP | CPU sin IPP | OpenCL |
|---|---|---|---|
| gris (`cvtColor`) | 0,24 | 0,24 | 0,03 |
| 1 CLAHE | 0,79 | 0,79 | 0,09 |
| 2 mediana 5×5 | 1,12 | 1,14 | 0,08 |
| 3 bilateral d = 9 | **43,07** | 4,38 | 0,28 |
| kernel DoG 11×11 (`filter2D`) | 11,60 | **12,05** | 0,16 |
| trazo (`convertTo`, `threshold`) | 0,80 | 0,70 | 0,16 |
| 4 dilatación | 0,15 | 0,14 | 0,07 |
| papel y boceto | 1,47 | 1,42 | 0,28 |
| eco (búfer y suma de 5 capas) | 6,64 | 5,56 | **0,98** |
| **suma** | **65,86** | **26,42** | **2,14** |

- **CPU con IPP:** la mayor parte del tiempo es el bilateral.
- **CPU sin IPP:** pesan más el DoG (con la DFT) y el eco.
- **OpenCL:** la etapa más cara es el eco, que no calcula casi nada pero mueve mucha memoria (sección 4.4).
- **Mediana 7:** la etapa de mediana tarda 28,23 ms en el pipeline OpenCL, contra 24,37 en la CPU: es la firma de la función sin versión OpenCL (bajar, calcular en CPU y subir). Además, mientras la CPU calcula, la GPU queda ociosa y baja a P5. Por eso el resto de etapas OpenCL también se vuelve más lento (el eco tarda 6,38 ms en vez de 0,98).

### 4.4 Transferencias y ancho de banda: VRAM frente a RAM

**PCIe.** Cada fotograma BGR ocupa 3·M·N bytes.

| Resolución | Bytes | Subida (RAM → VRAM) | Bajada (VRAM → RAM) |
|---|---|---|---|
| 640×480 | 0,92 MB | 0,23 ms = 4,0 GB/s | 0,21 ms = 4,3 GB/s |
| 1280×720 | 2,76 MB | 0,58 ms = 4,8 GB/s | 0,49 ms = 5,6 GB/s |
| 1920×1080 | 6,22 MB | 1,26 ms = 4,9 GB/s | 1,06 ms = 5,9 GB/s |

Es entre el 51 y el 75 % de los 7,88 GB/s teóricos del enlace PCIe 4.0 ×4 de este portátil. Las copias pequeñas rinden menos por el costo fijo de cada transferencia.

**VRAM frente a RAM.** La etapa de eco lee y escribe, por fotograma:

- la copia al búfer: 6·M·N bytes;
- la primera capa a flotante: 3 + 12 M·N;
- cuatro sumas `addWeighted`, cada una de (12 + 3 + 12)·M·N;
- la conversión final: 12 + 3 M·N.

En total son 144·M·N bytes: 132,7 MB por fotograma a 1280×720. Hace unas 3 operaciones por cada 27 bytes (0,1 FLOP/byte), así que en los dos dispositivos su tiempo lo marca el ancho de banda de la memoria, no el cálculo. Ancho de banda efectivo de esa etapa, según el perfil:

| Resolución | CPU sin IPP (RAM) | OpenCL (VRAM) | Razón |
|---|---|---|---|
| 640×480 | 1,57 ms = 28,1 GB/s | 0,34 ms = 131,4 GB/s | 4,7× |
| 1280×720 | 5,56 ms = 23,9 GB/s | 0,98 ms = 135,1 GB/s | 5,7× |
| 1920×1080 | 14,73 ms = 20,3 GB/s | 1,70 ms = 175,7 GB/s | 8,7× |

Esta es la demostración analítica que pide la rúbrica: para un mismo cálculo que solo mueve memoria, la GDDR6 de la GPU entrega entre 4,7 y 8,7 veces el ancho de banda efectivo de la RAM. Explica también por qué el eco sin boceto acelera el núcleo 5,3× pero el total solo 2,5×: con tan poco cálculo, las transferencias PCIe dominan.

### 4.5 Compilación JIT y primer fotograma

Aplicación con `--opencl` sobre `vtest.avi`, dos repeticiones por caso ([`jit_primer_fotograma.txt`](../resultados/etapa2/jit_primer_fotograma.txt)):

| Cachés de kernels compilados | Primer fotograma | Fotogramas siguientes (mediana) |
|---|---|---|
| Llenas: OpenCV (`~/.cache/opencv/4.x/opencl_cache`) y driver (`~/.nv/ComputeCache`) | 6,9 ms | 2,03 ms |
| Caché de OpenCV vacía, la del driver llena | 19,4–21,4 ms | 1,99–2,02 ms |
| **Las dos vacías** (`OPENCV_OPENCL_CACHE_DIR` nuevo y `CUDA_CACHE_DISABLE=1`) | **874–924 ms** | 2,00–2,14 ms |

- **Costo de la compilación real:** unos 0,9 s, el equivalente a ~450 fotogramas sostenidos.
- **Cuándo se paga:** solo la primera vez que se usa cada kernel en el equipo, o tras actualizar el driver.
- **Por qué no contamina las mediciones:** el calentamiento la deja fuera y los tiempos sostenidos no cambian con las cachés.
- **En el benchmark,** con la caché del driver llena, el primer fotograma de cada configuración tardó de 4,7 a 49 ms. Incluye cargar los programas nuevos (cada k o d es un programa distinto) y reservar las imágenes del nuevo tamaño.

### 4.6 A ritmo de cámara: estados de energía de la GPU

Con fotogramas seguidos, la GPU trabaja en P0 (~2 GHz) y PCIe gen4. Al procesar un fotograma cada 33,3 ms, como con una cámara de 30 FPS, la GPU está ocupada solo ~2 ms de cada 33 y el driver baja su energía:

| | 640×480 | 1280×720 |
|---|---|---|
| OpenCL, fotogramas seguidos | 1,43 ms (P0 2010 MHz, gen4) | 2,99 ms (P0 1995 MHz, gen4) |
| OpenCL, ritmo de 30 FPS | **8,83 ms** (P8 210 MHz, gen1) | **13,47 ms** (P5 547 MHz, gen2) |
| CPU sin IPP, ritmo de 30 FPS | 8,98 ms | 25,39 ms |

- **Se reprodujo igual en la segunda corrida** (8,77 ms en P8 y 13,23 ms en P5) y también con la interfaz gráfica.
- **La CPU no cambia**, porque está ocupada todo el período.
- **Lo que importa para el tiempo real:** a 30 FPS, OpenCL sigue muy por debajo de los 33,3 ms del período, mientras que la CPU por defecto a 1280×720 (63 ms) no llega a los 30 FPS.
- **Qué se ve en la demostración:** los ms de OpenCL en pantalla serán los de este estado. La tecla `b` mide con fotogramas seguidos y muestra la capacidad sostenida.

### 4.7 Equivalencia de la salida

Diferencias entre la salida OpenCL y cada CPU en 30 fotogramas, en niveles de 0 a 255:

| Configuración | Contra la CPU con IPP | Contra la CPU sin IPP |
|---|---|---|
| Por defecto, 640×480 / 1280×720 / 1920×1080 | máx 12; MAE 0,0176 / 0,0125 / 0,0108; PSNR 64,8 / 66,4 / 67,1 dB | igual |
| k = 5, 640×480 / 1280×720 | máx 29 / 25; MAE 0,019 / 0,014 | igual |
| d = 5, 640×480 / 1280×720 | MAE **0,52 / 0,54**; 6,1 / 6,6 % de valores con diferencia > 2 | MAE 0,018 / 0,010; 0,04 / 0,02 % > 2 |
| Carga máxima, 1280×720 | máx 3; MAE 0,013 | igual |
| Solo eco | **0 (idéntico)** | **0 (idéntico)** |

- **El eco sin boceto coincide bit a bit:** la suma ponderada y su redondeo son los mismos.
- **Las diferencias nacen en CLAHE y el bilateral (±1–2 niveles)** y las amplifica el trazo. La rampa D = G·max(0, −E − τ) cumple |ΔD| ≤ G·|ΔE| + 1. Con la diferencia máxima medida en la salida del DoG (|ΔE| = 0,25 a 1280×720, 0,36 a 1920×1080), la cota es 13,6 y 19,1 niveles; en el trazo se midieron 9 y 18.
- **Luego el eco divide cada capa por 5.** Solo cambian los píxeles cerca del umbral τ, así que el MAE queda en centésimas.
- **Con k = 5 la amplificación es mayor:** h(0,0) = 0,45 contra 0,089 con k = 11.
- **El MAE alto con d = 5 no es de OpenCL:** el bilateral de IPP redondea distinto con ese radio, y sin IPP desaparece.
- **Prueba sintética T26 (640×480):** cadena por etapa gris 0, CLAHE 1, mediana 1, bilateral 2, DoG 0,288, trazo 13, boceto 13 y salida 5 (imagen [`T26_cpu_opencl_diferencia_x50.png`](../../figuras/etapa2_T26_cpu_opencl_diferencia_x50.png)).

### 4.8 Memoria de la aplicación en cada modo

Procesos separados sobre los 795 fotogramas de `vtest.avi`, 768×576 ([`app_cpu_vs_opencl.txt`](../resultados/etapa2/app_cpu_vs_opencl.txt)):

| Modo | ms por fotograma (mediana) | FPS del pipeline | RAM pico del proceso | VRAM del proceso |
|---|---|---|---|---|
| CPU, OpenCV por defecto (IPP) | 32,02 | 31,2 | 104,1 MB | 0 MB |
| CPU sin IPP (`OPENCV_IPP=disabled`) | 13,86 | 72,2 | 103,5 MB | 0 MB |
| OpenCL (`--opencl`) | 0,29 + 1,34 + 0,27 = 1,92 | 520,7 | 272,3 MB | 146 MB |
| `UMat` sin dispositivo OpenCL | 32,96 | 30,3 | 135,8 MB | 0 MB |

![Memoria por modo](../../figuras/etapa2_grafica_memoria_por_modo.png)

- **RAM extra del modo OpenCL:** unos 168 MB. Activar OpenCL (runtime, contexto y cola) ya sube la RAM de 127,3 a 321,5 MB antes de procesar un fotograma, así que el aumento viene de inicializar OpenCL y no de las imágenes; no se midió su reparto dentro del driver. Las imágenes del pipeline (búfer de 5 capas, etapas y acumulador en flotante) pasan a la VRAM.
- **De los 146 MB de VRAM,** 112 son solo del contexto OpenCL (medido al activarlo en el benchmark).
- **En modo CPU el proceso no toca la GPU:** OpenCL se activa solo al elegirlo.
- **Estabilidad (T30):** con un búfer de 81 fotogramas durante 400 iteraciones, la RAM (397,1 → 397,1 MB) y la VRAM (208 → 208 MB) no crecen.

### 4.9 Reproducibilidad

Comparando las dos corridas, con las medianas de las configuraciones de fotogramas seguidos, la mayor diferencia fue:

- OpenCL: 4,7 %;
- CPU sin IPP: 3,6 %;
- CPU con IPP: 13,3 %, en k = 21 a 640×480 (22,56 contra 25,57 ms). Su bilateral de un solo hilo depende más del turbo de un núcleo.

Las configuraciones a ritmo de cámara y con mediana 7 repitieron los mismos estados de energía.

## 5. Evidencia de ejecución real en la GPU

No se da por hecho que la GPU trabaja solo porque `cv::ocl::haveOpenCL()` devuelve verdadero. Hay seis evidencias independientes:

1. **El dispositivo que usa OpenCV.** `describirOpenCL()` informa NVIDIA GeForce RTX 3060 Laptop GPU, OpenCL 3.0 CUDA, driver 620.70.06, 30 unidades de cómputo y 5825 MB. `clinfo -l` confirma una sola plataforma (NVIDIA CUDA), así que no hay otro dispositivo OpenCL al que OpenCV pudiera caer.
2. **Memoria del proceso en la GPU.** `nvidia-smi` lista al proceso con 146 MB en modo OpenCL y no lo lista en modo CPU (0 MB).
3. **Uso de la GPU en el tiempo.** Promedio del monitor de `nvidia-smi` dentro de cada ventana de medición: **0,3 %** mientras se mide la CPU con IPP, **0,0 %** con la CPU sin IPP y **53,4 %** con OpenCL. No llega al 100 % porque en cada fotograma también hay transferencias y esperas del lado de la CPU, y a 640×480 los kernels son muy cortos.

   ![Uso de la GPU durante el benchmark](../../figuras/etapa2_grafica_uso_gpu_benchmark.png)
4. **Los kernels que se compilaron.** La caché de OpenCV del benchmark ([`kernels_opencl_compilados.txt`](../resultados/etapa2/kernels_opencl_compilados.txt)) tiene un programa OpenCL por cada función del pipeline:
   - de `imgproc`: `color_rgb` (`cvtColor`), `clahe`, `medianFilter`, `bilateral`, `filter2D`, `threshold` y `morph` (dilatación);
   - de `core`: `arithm` (`addWeighted`, `multiply`, `bitwise_not`), `convert` (`convertTo`), `copyset` (copias) y `copymakeborder` (bordes del bilateral).
5. **El perfil por etapa.** Cada etapa OpenCL tarda distinto que en la CPU: por ejemplo, el bilateral 0,28 contra 4,38 ms. Y la única que no tiene versión OpenCL (mediana 7) aparece con el tiempo de la CPU más las transferencias.
6. **La propia salida.** Con OpenCL, el resultado difiere del de la CPU en redondeos mínimos (MAE 0,005–0,018). Con OpenCL apagado, la misma ruta `UMat` da una diferencia de exactamente 0 (T29). Esa diferencia distinta de cero muestra que los fotogramas los calculó otra implementación, los kernels de la GPU, y no el código de CPU.


## 6. Problemas encontrados y soluciones

1. **La CPU por defecto era artificialmente lenta (IPP).** El primer barrido daba speedups de hasta 86×. El perfil por etapa mostró que casi todo el tiempo de la CPU estaba en el bilateral (43 ms de 65 a 1280×720), y sin IPP ese filtro tarda 4,4 ms. La causa está en el código de OpenCV: el bilateral de IPP decide sus hilos con `ippiSuggestThreadsNum` = (M·N·bytes·2) / caché L2, con tope en los hilos de OpenCV. Con 1,25 MB de L2 por núcleo da 1 hilo hasta 1280×720 y 3 a 1920×1080. La medición lo confirma: la CPU con IPP ocupa 1,1 núcleos con d = 25 y 3,1 a 1080p, contra 4 o 5 sin IPP. **Solución:** medir la CPU con y sin IPP, calcular el speedup contra la más rápida y agregar la barrita `IPP` para mostrarlo en vivo. No se tocó el algoritmo.
2. **Estados de energía de la GPU.** En el primer barrido rápido, algunas configuraciones de 640×480 salían 2 o 3 veces más lentas en OpenCL, sin relación con el algoritmo. Con fotogramas seguidos, la GPU necesita carga continua para subir de frecuencia. **Solución:** calentamiento mínimo de 1 s y registro del estado de la GPU en cada medición. Con eso, todas las mediciones sostenidas quedaron en P0, ~2 GHz y PCIe gen4. El mismo fenómeno es real en la aplicación a 30 FPS y se documenta en la sección 4.6.
3. **La compilación JIT quedaba fuera del cronómetro.** En la primera versión del barrido, la comparación de equivalencia (que también ejecuta OpenCL) corría antes de medir OpenCL, y compilaba los kernels sin que se midiera. Se movió después de las mediciones y se repitieron las dos corridas.
4. **CSV mal formado.** Los nombres de pipeline (`CPU (Mat, IPP)`) llevan coma y se escribían sin comillas; lo detectó el script de gráficas. Corregido antes de la corrida definitiva.
5. **OpenCL con ASan.** Bajo AddressSanitizer el driver de NVIDIA no podía crear el contexto (T26 quedaba omitida) hasta usar `ASAN_OPTIONS=protect_shadow_gap=0`, porque necesita mapear memoria en la zona que ASan reserva. Además deja 4 reservas (183 bytes) sin liberar al iniciarse, todas dentro de `libnvidia-opencl.so`; se suprimen solo para esa biblioteca.
6. **Caché de OpenCL de otro driver.** Al primer uso, OpenCV detectó la caché de kernels del driver anterior (615.78.08) y la borró él mismo (mensaje `prepareCacheDirectoryForContext`). Es su comportamiento normal tras actualizar el driver.

## 7. Limitaciones

- Un solo equipo, portátil: CPU y GPU comparten la refrigeración y el límite de potencia. Las cifras cambian con la temperatura, con el cargador y con otros programas abiertos. Las dos corridas se hicieron conectadas a la corriente.
- La webcam no estaba conectada. La entrada es `vtest.avi` (768×576), reescalado: a 1280×720 y 1920×1080 los fotogramas tienen menos detalle fino que los de una cámara real de esa resolución. El costo de estos filtros casi no depende del contenido.
- La memoria de la GPU se obtiene de `nvidia-smi`, solo con NVIDIA. Incluye el contexto OpenCL del driver, no solo las imágenes. Con otra GPU se muestra "no medible".
- La causa interna de la latencia a ritmo de cámara (estado P5/P8 y PCIe gen1/gen2) es la gestión de energía del driver de NVIDIA. Se midió el efecto y el estado que reporta `nvidia-smi`, pero no se puede fijar la frecuencia sin permisos de administrador, y no se cambió la configuración del sistema.
- Las ventanas con OpenCV 4.14 (GTK3) no se pudieron abrir aquí (no hay pantalla para la sesión de pruebas). La interfaz se ejecutó con OpenCV 5.0 y Qt offscreen, en los dos pipelines. La tecla `b` y el movimiento de las barritas necesitan teclado y ratón: quedan para la prueba en vivo.
- El perfil por etapa espera a la GPU al final de cada etapa, así que su suma es un poco mayor que el tiempo del núcleo medido sin esas esperas.

## 8. Cómo ejecutar la demostración en CachyOS

Desde la carpeta del proyecto, con el cargador conectado:

```bash
cmake -S . -B build && cmake --build build -j          # OpenCV 4.14 (o -DOpenCV_DIR=/usr/lib/cmake/opencv5)
cd build && ctest -j4 && cd ..                         # 31 pruebas

# Demostración en vivo (webcam 0; o la ruta de un vídeo). En otra terminal, el consumo de la GPU:
nvidia-smi --query-gpu=pstate,utilization.gpu,clocks.sm,memory.used,pcie.link.gen.gpucurrent --format=csv -l 1
./build/vision.bin                      # pipeline CPU; barrita OpenCL = 1 para cambiar a la GPU; tecla b = comparar
./build/vision.bin --opencl             # o empezar directamente en OpenCL

# Benchmark reproducible (unos 10 minutos) y gráficas:
VIDEO=~/vision-computador/librerias/src/opencv/samples/data/vtest.avi
./build/vision.bin "$VIDEO" --benchmark resultados/etapa2/benchmark
python3 docs/graficas_etapa2.py   # Python 3 con matplotlib

# Memoria de la aplicación en cada modo (procesos separados):
./build/vision.bin "$VIDEO" --sin-ventanas
OPENCV_IPP=disabled ./build/vision.bin "$VIDEO" --sin-ventanas
./build/vision.bin "$VIDEO" --sin-ventanas --opencl
OPENCV_OPENCL_DEVICE=disabled ./build/vision.bin "$VIDEO" --sin-ventanas --opencl   # sin OpenCL: avisa y sigue
```

Guion sugerido para la sustentación:

1. Mostrar el modo CPU y su tiempo en pantalla.
2. Subir `Kernel DoG` y `Bilateral` para saturar la CPU y ver cómo crecen los ms.
3. Poner `OpenCL` = 1 y mostrar el consumo de la GPU en la otra terminal.
4. Pulsar `b` para la comparación con los mismos fotogramas.
5. Poner `IPP` = 0 para mostrar que la comparación justa es contra la CPU sin IPP.

## 9. Qué falta para VTK (Etapa 3) y Android (Etapa 4)

**Etapa 3, VTK con `cv::viz`** (30 % de la rúbrica; 15 % si no se integra). El OpenCV 4.14 del equipo ya trae el módulo (`libopencv_viz.so.4.14.0`, VTK 9.7.1). Falta:

- mostrar la salida del pipeline como textura de una primitiva 3D (`viz::WImage3D` sobre un plano o un cubo que gira) en una `viz::Viz3d`, en lugar de `imshow`;
- en cada fotograma, actualizar la textura con la imagen que ya se baja de la VRAM (`copyTo` a `Mat`) y llamar a `spinOnce`;
- medir cuánto cuesta esa actualización y si VTK limita los FPS;
- mantener las barritas en una ventana HighGUI aparte, porque `viz` no tiene trackbars.

**Etapa 4, Android con JNI.** No se instaló nada, como se pidió. `EcoBoceto.hpp/.cpp` solo usan `core` e `imgproc`, así que compilan con el NDK sin cambios. De `Rendimiento.cpp`, la lectura de `/proc/self/status` funciona en Android y `nvidia-smi` no existe (la VRAM queda "no medible", caso ya contemplado). Falta:

- Android Studio con NDK y CMake, y el SDK de OpenCV para Android con OpenCL;
- el puente JNI: fotograma RGBA de la cámara → BGR → `procesar` → RGBA;
- la interfaz con barras para el kernel, el bilateral y CPU/OpenCL, y la vista de ms y memoria.

OpenCL en el teléfono depende de su GPU (Adreno o Mali) y de que el fabricante incluya `libOpenCL.so`. Si no está, la T-API ejecuta el pipeline `UMat` en la CPU, el comportamiento que comprueba T29.

