# Benchmark CPU frente a OpenCL

## 9. Resultados

### 9.1 Equivalencia CPU/OpenCL

- **T26:** 40 fotogramas a 640×480 con los parámetros de la app.
  - Solo eco: diferencia máxima ≤ 1, que es el redondeo final.
  - Con boceto: MAE ≤ 0,1 niveles, ≤ 0,1 % de valores con diferencia > 2 y PSNR ≥ 50 dB.
- **En el benchmark** (21 configuraciones con boceto): MAE de 0,0097 a 0,0189 y PSNR de 59,4 a 67,7 dB frente a la CPU sin IPP. Frente a la CPU con IPP son iguales salvo con d = 5, donde el bilateral de IPP difiere (MAE 0,52 y 0,54; PSNR 46,8 y 46,5 dB). El eco solo es idéntico bit a bit.
- **Sin OpenCL:** la ruta `UMat` da diferencia exactamente 0 (T29). Esto muestra que las pequeñas diferencias con OpenCL vienen de los kernels de la GPU.

### 9.2 Tiempos y speedup (escritorio, RTX 3060)

*Tabla 5. Mediana de ms por fotograma, FPS de procesamiento y speedup contra la CPU más rápida (RTX 3060 Laptop e i7-11370H). Fotogramas seguidos, salvo la última fila. Fuente: [`resultados/etapa2/benchmark/benchmark.md`](../../evidencias/resultados/etapa2/benchmark/benchmark.md).*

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

![FPS por resolución](../../figuras/etapa2_grafica_fps_por_resolucion.png)

*Figura 7. FPS de procesamiento por resolución con los parámetros por defecto (k = 11, d = 9) y fotogramas seguidos: mejor CPU frente a OpenCL. Fuente: `resultados/etapa2/benchmark/`, gráfica de `docs/graficas_etapa2.py`.*

![Saturación](../../figuras/etapa2_grafica_carga_kernel_bilateral.png)

*Figura 8. Saturación a 1280×720: mediana de ms por fotograma al subir k (kernel DoG) y d (bilateral), en CPU con y sin IPP y en OpenCL. Fuente: `resultados/etapa2/benchmark/benchmark.md`.*

### 9.3 Memoria en cada modo

*Tabla 6. Memoria por modo en procesos separados, con los 795 fotogramas de `vtest.avi` (768×576). FPS del pipeline = 1000 / mediana; RAM pico = VmHWM; VRAM según `nvidia-smi`. Fuente: [`resultados/etapa2/app_cpu_vs_opencl.txt`](../../evidencias/resultados/etapa2/app_cpu_vs_opencl.txt).*

| Modo | ms por fotograma | FPS del pipeline | RAM pico | VRAM del proceso |
|---|---|---|---|---|
| CPU (IPP) | 32,02 | 31,2 | 104,1 MB | 0 MB |
| CPU sin IPP | 13,86 | 72,2 | 103,5 MB | 0 MB |
| OpenCL | 1,92 | 520,7 | 272,3 MB | 146 MB (112 MB son del contexto) |
| `UMat` sin dispositivo | 32,96 | 30,3 | 135,8 MB | 0 MB |

**Lectura, sin extrapolar:** el modo OpenCL usa 168 MB más de RAM pico que la CPU (272,3 frente a 104,1 MB). El benchmark mide que solo activar OpenCL (runtime, contexto y cola) sube la RAM del proceso de 127,3 a 321,5 MB antes de procesar un fotograma: el aumento viene de inicializar OpenCL y no de las imágenes; no se midió cómo se reparte dentro del driver. La VRAM del proceso es 146 MB, y 112 MB aparecen al crear el contexto. En Android no hay medida de memoria de la GPU por proceso (sección 11).

![Memoria por modo](../../figuras/etapa2_grafica_memoria_por_modo.png)

*Figura 9. RAM pico y VRAM del proceso (MB) en cada modo, en las condiciones de la tabla 6. Fuente: `resultados/etapa2/app_cpu_vs_opencl.txt`.*

### 9.4 Evidencia de ejecución en la GPU

- **Dispositivo:** el que informa OpenCV es la RTX 3060, y `clinfo` muestra una sola plataforma.
- **Memoria en la GPU:** `nvidia-smi` lista al proceso con 146 MB solo en modo OpenCL.
- **Uso de la GPU:** promedio de 53,4 % durante la medición OpenCL, contra 0,3 % y 0,0 % en CPU.
- **Kernels compilados:** la caché de OpenCV tiene un programa por cada función del pipeline.
- **Perfil por etapa** (1280×720, valores por defecto): el bilateral tarda 0,28 ms en OpenCL y 4,38 ms en la CPU sin IPP; el DoG, 0,16 frente a 12,05 ms.
- **Salida:** difiere mínimamente de la CPU, mientras que la ruta `UMat` sin OpenCL da diferencia 0.

![Uso de la GPU](../../figuras/etapa2_grafica_uso_gpu_benchmark.png)

*Figura 10. Uso de la GPU (%) según `nvidia-smi` a lo largo del benchmark completo, por tramos de CPU y de OpenCL. Fuente: `resultados/etapa2/nvidia_smi_monitor.csv`.*

## 10. Discusión

1. **La CPU de referencia importa.** El bilateral de IPP usa un solo hilo hasta 720p: la CPU «por defecto» es más lenta que sin IPP. Comparar contra ella inflaría el speedup (hasta 86×). Por eso se reporta contra la más rápida.
2. **Las transferencias limitan el speedup.** A 720p, subir y bajar cuesta 1,07 de 2,99 ms. Con un razonamiento tipo Amdahl (las transferencias no se aceleran), contra la CPU sin IPP el speedup no podría pasar de ~24× aunque el núcleo fuera instantáneo.
3. **La GPU necesita carga sostenida.** Con 30 FPS, entre fotogramas la GPU se queda ociosa y baja de energía: OpenCL ≈ CPU. Con fotogramas seguidos se mantiene en P0. La demostración debe hacerse con la NVIDIA dibujando (PRIME).
4. **Fallbacks:** la mediana > 5 no tiene versión OpenCL en OpenCV 4.14 y vuelve a la CPU (1,3×). En móviles, `filter2D` con kernels grandes podría caer a la CPU según el tamaño de grupo de trabajo de la GPU. El perfil por etapa del benchmark de la app lo revelaría en un teléfono con OpenCL; en el Galaxy A56 no se pudo comprobar, porque OpenCV no encontró OpenCL.
5. **Escritorio frente a móvil** (características generales de cada plataforma, no mediciones):

   *Tabla 10. Escritorio frente a móvil.*

   | | Escritorio | Móvil |
   |---|---|---|
   | GPU y memoria | Discreta, con VRAM propia y PCIe | Integrada, con memoria compartida |
   | Runtime OpenCL | Presente en este equipo (driver NVIDIA) | Opcional, depende del fabricante; desde Android 12 hay que declararlo |
   | Calor | Ventiladores | Estrangulamiento térmico sin ventilador |

   Por eso la app mide la temperatura y no supone que hay OpenCL. El Galaxy A56 mostró justo ese caso: el fabricante publica `libOpenCL.so`, pero OpenCV no encontró un runtime utilizable y la app procesó en la CPU.

