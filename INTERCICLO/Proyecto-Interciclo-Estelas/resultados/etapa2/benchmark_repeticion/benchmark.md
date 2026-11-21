# Benchmark del pipeline dual: CPU (cv::Mat) vs OpenCL (cv::UMat)

Generado por `vision.bin --benchmark`. Todos los valores son mediciones de esta ejecución.

- OpenCV 4.14.0; CPU con 8 hilos (TBB (ver 2023.1 interface 12190))
- OpenCL: NVIDIA GeForce RTX 3060 Laptop GPU | OpenCL 3.0 CUDA | driver 620.70.06 | 30 unidades de cómputo | 5825 MB
- Activar OpenCL (runtime, contexto, cola): 174.1 ms; RAM del proceso 127.7 -> 318.7 MB; VRAM del proceso 112 MB
- Entrada: `/home/josue/vision-computador/librerias/src/opencv/samples/data/vtest.avi`. Fotogramas: 40 distintos, cargados en RAM antes de medir (768x576, reescalados a cada resolución). Los tres pipelines reciben los mismos fotogramas y parámetros.
- Por configuración y pipeline: calentamiento de max(30 fotogramas, capacidad del búfer, 1 s), 100 fotogramas medidos, 20 para el perfil y 30 para la equivalencia.
- Tiempos en ms por fotograma (mediana). CPU total = procesar(). OpenCL total = subida + núcleo + bajada, cada parte cerrada con `cv::ocl::finish()`.
- S núcleo = T_CPU / T_núcleo,OpenCL y S total = T_CPU / (T_subida + T_núcleo + T_bajada), con T_CPU = la CPU más rápida de las dos (con o sin IPP). FPS = 1000 / media del tiempo total.
- GPU al medir: estado de energía, reloj SM y generación PCIe según nvidia-smi al terminar cada medición.
- "A ritmo de cámara": cada fotograma empieza 33,3 ms después del anterior, como en la aplicación con una cámara de 30 FPS; entre fotogramas la CPU y la GPU quedan ociosas. Las demás filas procesan fotogramas seguidos.

## Tiempos por fotograma y speedup

| Resolución | Configuración | CPU con IPP | CPU sin IPP | OpenCL subida | OpenCL núcleo | OpenCL bajada | OpenCL total | FPS mejor CPU | FPS OpenCL | S núcleo | S total | S total vs CPU por defecto | 1.er fotograma OpenCL | Núcleos CPU ocupados (IPP / sin IPP / OpenCL) | GPU al medir |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 640x480 | defecto (k=11, d=9) | 21.83 | 9.43 | 0.23 | 0.97 | 0.22 | 1.41 | 105.4 | 690.2 | 9.8x | 6.7x | 15.4x | 9.7 ms | 1.8 / 3.9 / 2.2 | P0 1995 MHz PCIe gen4 |
| 640x480 | k=5 | 19.04 | 6.72 | 0.23 | 0.93 | 0.22 | 1.38 | 148.9 | 711.7 | 7.2x | 4.9x | 13.8x | 6.9 ms | 1.9 / 5.1 / 2.2 | P0 1995 MHz PCIe gen4 |
| 640x480 | k=21 | 25.57 | 10.22 | 0.23 | 1.12 | 0.22 | 1.57 | 97.4 | 613.8 | 9.1x | 6.5x | 16.3x | 7.9 ms | 1.6 / 3.6 / 2.2 | P0 1995 MHz PCIe gen4 |
| 640x480 | k=31 | 22.46 | 10.71 | 0.23 | 1.42 | 0.22 | 1.88 | 92.7 | 487.4 | 7.5x | 5.7x | 11.9x | 10.1 ms | 1.7 / 3.5 / 2.1 | P0 1995 MHz PCIe gen4 |
| 640x480 | d=5 | 8.70 | 7.87 | 0.23 | 0.96 | 0.22 | 1.41 | 125.6 | 687.6 | 8.2x | 5.6x | 6.2x | 6.3 ms | 2.9 / 3.8 / 2.2 | P0 1995 MHz PCIe gen4 |
| 640x480 | d=15 | 49.29 | 13.19 | 0.23 | 0.98 | 0.22 | 1.43 | 75.3 | 689.2 | 13.4x | 9.2x | 34.4x | 7.5 ms | 1.3 / 4.0 / 2.2 | P0 1965 MHz PCIe gen4 |
| 640x480 | d=25 | 134.71 | 25.17 | 0.23 | 1.19 | 0.22 | 1.64 | 39.9 | 594.0 | 21.1x | 15.3x | 82.1x | 12.7 ms | 1.1 / 4.2 / 2.2 | P0 1890 MHz PCIe gen4 |
| 640x480 | carga maxima (k=31, d=25) | 131.29 | 25.64 | 0.23 | 1.46 | 0.22 | 1.91 | 38.7 | 508.9 | 17.6x | 13.4x | 68.8x | 12.9 ms | 1.1 / 4.0 / 2.2 | P0 1897 MHz PCIe gen4 |
| 640x480 | mediana 7 (sin version OpenCL) | 28.79 | 16.91 | 0.74 | 11.93 | 0.64 | 13.31 | 59.0 | 73.5 | 1.4x | 1.3x | 2.2x | 16.3 ms | 1.6 / 2.8 / 2.0 | P5 457 MHz PCIe gen2 |
| 640x480 | solo eco (sin boceto) | 1.21 | 1.18 | 0.23 | 0.34 | 0.22 | 0.79 | 806.6 | 1212.7 | 3.5x | 1.5x | 1.5x | 5.8 ms | 1.0 / 1.0 / 2.1 | P0 1995 MHz PCIe gen4 |
| 640x480 | defecto a ritmo de camara (30 FPS) | 21.18 | 9.42 | 1.42 | 6.13 | 1.20 | 8.77 | 104.1 | 113.7 | 1.5x | 1.1x | 2.4x | 6.8 ms | 1.1 / 1.1 / 1.3 | P8 210 MHz PCIe gen1 |
| 1280x720 | defecto (k=11, d=9) | 64.26 | 26.66 | 0.58 | 1.91 | 0.48 | 2.97 | 37.1 | 331.7 | 13.9x | 9.0x | 21.6x | 17.6 ms | 1.4 / 3.0 / 2.1 | P0 1995 MHz PCIe gen4 |
| 1280x720 | k=5 | 56.47 | 18.06 | 0.58 | 1.88 | 0.49 | 2.96 | 54.9 | 328.4 | 9.6x | 6.1x | 19.1x | 19.3 ms | 1.4 / 4.0 / 2.1 | P0 1995 MHz PCIe gen4 |
| 1280x720 | k=21 | 66.30 | 28.31 | 0.58 | 2.15 | 0.48 | 3.21 | 35.1 | 304.5 | 13.2x | 8.8x | 20.6x | 21.1 ms | 1.4 / 2.9 / 2.1 | P0 1980 MHz PCIe gen4 |
| 1280x720 | k=31 | 66.47 | 28.67 | 0.58 | 2.63 | 0.49 | 3.70 | 34.7 | 265.8 | 10.9x | 7.7x | 18.0x | 23.3 ms | 1.4 / 2.9 / 2.1 | P0 1980 MHz PCIe gen4 |
| 1280x720 | d=5 | 25.60 | 22.86 | 0.58 | 1.88 | 0.49 | 2.97 | 42.7 | 324.7 | 12.1x | 7.7x | 8.6x | 18.9 ms | 1.9 / 2.6 / 2.1 | P0 1995 MHz PCIe gen4 |
| 1280x720 | d=15 | 145.70 | 33.74 | 0.58 | 2.02 | 0.48 | 3.09 | 29.4 | 313.4 | 16.7x | 10.9x | 47.2x | 23.1 ms | 1.2 / 3.9 / 2.1 | P0 1905 MHz PCIe gen4 |
| 1280x720 | d=25 | 398.04 | 61.32 | 0.58 | 3.09 | 0.48 | 4.15 | 16.1 | 238.3 | 19.9x | 14.8x | 95.9x | 29.9 ms | 1.1 / 5.0 / 2.1 | P0 1702 MHz PCIe gen4 |
| 1280x720 | carga maxima (k=31, d=25) | 399.05 | 62.12 | 0.58 | 3.56 | 0.49 | 4.67 | 16.0 | 212.4 | 17.4x | 13.3x | 85.5x | 35.1 ms | 1.1 / 4.9 / 2.1 | P0 1770 MHz PCIe gen4 |
| 1280x720 | mediana 7 (sin version OpenCL) | 87.24 | 49.50 | 2.07 | 37.08 | 1.74 | 40.90 | 20.1 | 24.0 | 1.3x | 1.2x | 2.1x | 47.7 ms | 1.3 / 2.1 / 1.9 | P5 510 MHz PCIe gen2 |
| 1280x720 | solo eco (sin boceto) | 5.18 | 5.28 | 0.58 | 0.98 | 0.48 | 2.05 | 187.9 | 476.5 | 5.3x | 2.5x | 2.5x | 11.7 ms | 1.0 / 1.0 / 2.1 | P0 1987 MHz PCIe gen4 |
| 1280x720 | defecto a ritmo de camara (30 FPS) | 63.31 | 25.40 | 2.10 | 9.38 | 1.74 | 13.23 | 38.6 | 75.0 | 2.7x | 1.9x | 4.8x | 23.7 ms | 1.4 / 2.4 / 1.4 | P5 517 MHz PCIe gen2 |
| 1920x1080 | defecto (k=11, d=9) | 70.96 | 58.64 | 1.26 | 3.89 | 1.04 | 6.17 | 16.9 | 160.0 | 15.1x | 9.5x | 11.5x | 40.3 ms | 3.0 / 2.7 / 2.0 | P0 1980 MHz PCIe gen4 |

## Diferencia entre la salida de cada CPU y la de OpenCL (mismos 30 fotogramas, desde el primero)

| Resolución | Configuración | Comparado con | Máx. dif. | MAE | PSNR (dB) | % valores con dif. > 2 | Máx. dif. por etapa: gris / CLAHE / mediana / bilateral / DoG / trazo / boceto / salida |
|---|---|---|---|---|---|---|---|
| 640x480 | defecto (k=11, d=9) | CPU (Mat, IPP) | 12 | 0.0176 | 64.8 | 0.019 | 0 / 1 / 1 / 2 / 0.2883 / 11 / 11 / 5 |
| 640x480 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 12 | 0.0176 | 64.8 | 0.019 | 0 / 1 / 1 / 2 / 0.2883 / 11 / 11 / 5 |
| 640x480 | k=5 | CPU (Mat, IPP) | 29 | 0.0189 | 59.4 | 0.214 | 0 / 1 / 1 / 2 / 0.8299 / 42 / 42 / 15 |
| 640x480 | k=5 | CPU (Mat, sin IPP) | 29 | 0.0189 | 59.4 | 0.214 | 0 / 1 / 1 / 2 / 0.8299 / 42 / 42 / 15 |
| 640x480 | k=21 | CPU (Mat, IPP) | 5 | 0.0179 | 65.4 | 0.004 | 0 / 1 / 1 / 2 / 0.1515 / 8 / 8 / 3 |
| 640x480 | k=21 | CPU (Mat, sin IPP) | 5 | 0.0179 | 65.4 | 0.004 | 0 / 1 / 1 / 2 / 0.1515 / 8 / 8 / 3 |
| 640x480 | k=31 | CPU (Mat, IPP) | 4 | 0.0167 | 65.8 | 0.001 | 0 / 1 / 1 / 2 / 0.0814 / 4 / 4 / 2 |
| 640x480 | k=31 | CPU (Mat, sin IPP) | 4 | 0.0167 | 65.8 | 0.001 | 0 / 1 / 1 / 2 / 0.0814 / 4 / 4 / 2 |
| 640x480 | d=5 | CPU (Mat, IPP) | 13 | 0.5199 | 46.8 | 6.099 | 0 / 1 / 1 / 2 / 0.3700 / 13 / 13 / 9 |
| 640x480 | d=5 | CPU (Mat, sin IPP) | 13 | 0.0177 | 64.2 | 0.042 | 0 / 1 / 1 / 1 / 0.3050 / 13 / 13 / 7 |
| 640x480 | d=15 | CPU (Mat, IPP) | 12 | 0.0171 | 65.1 | 0.016 | 0 / 1 / 1 / 2 / 0.2562 / 13 / 13 / 6 |
| 640x480 | d=15 | CPU (Mat, sin IPP) | 12 | 0.0171 | 65.1 | 0.016 | 0 / 1 / 1 / 2 / 0.2562 / 13 / 13 / 6 |
| 640x480 | d=25 | CPU (Mat, IPP) | 9 | 0.0178 | 64.9 | 0.017 | 0 / 1 / 1 / 1 / 0.2591 / 10 / 10 / 5 |
| 640x480 | d=25 | CPU (Mat, sin IPP) | 9 | 0.0178 | 64.9 | 0.017 | 0 / 1 / 1 / 1 / 0.2591 / 10 / 10 / 5 |
| 640x480 | carga maxima (k=31, d=25) | CPU (Mat, IPP) | 3 | 0.0155 | 66.2 | 0.000 | 0 / 1 / 1 / 1 / 0.0600 / 3 / 3 / 1 |
| 640x480 | carga maxima (k=31, d=25) | CPU (Mat, sin IPP) | 3 | 0.0155 | 66.2 | 0.000 | 0 / 1 / 1 / 1 / 0.0600 / 3 / 3 / 1 |
| 640x480 | mediana 7 (sin version OpenCL) | CPU (Mat, IPP) | 13 | 0.0141 | 65.8 | 0.016 | 0 / 1 / 1 / 2 / 0.2338 / 9 / 9 / 4 |
| 640x480 | mediana 7 (sin version OpenCL) | CPU (Mat, sin IPP) | 13 | 0.0141 | 65.8 | 0.016 | 0 / 1 / 1 / 2 / 0.2338 / 9 / 9 / 4 |
| 640x480 | solo eco (sin boceto) | CPU (Mat, IPP) | 0 | 0.0000 | inf | 0.000 | - / - / - / - / - / - / - / 0 |
| 640x480 | solo eco (sin boceto) | CPU (Mat, sin IPP) | 0 | 0.0000 | inf | 0.000 | - / - / - / - / - / - / - / 0 |
| 640x480 | defecto a ritmo de camara (30 FPS) | CPU (Mat, IPP) | 12 | 0.0176 | 64.8 | 0.019 | 0 / 1 / 1 / 2 / 0.2883 / 11 / 11 / 5 |
| 640x480 | defecto a ritmo de camara (30 FPS) | CPU (Mat, sin IPP) | 12 | 0.0176 | 64.8 | 0.019 | 0 / 1 / 1 / 2 / 0.2883 / 11 / 11 / 5 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat, IPP) | 12 | 0.0125 | 66.4 | 0.012 | 0 / 1 / 1 / 1 / 0.2517 / 9 / 9 / 5 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 12 | 0.0125 | 66.4 | 0.012 | 0 / 1 / 1 / 1 / 0.2517 / 9 / 9 / 5 |
| 1280x720 | k=5 | CPU (Mat, IPP) | 25 | 0.0136 | 60.8 | 0.151 | 0 / 1 / 1 / 1 / 0.5212 / 24 / 24 / 14 |
| 1280x720 | k=5 | CPU (Mat, sin IPP) | 25 | 0.0136 | 60.8 | 0.151 | 0 / 1 / 1 / 1 / 0.5212 / 24 / 24 / 14 |
| 1280x720 | k=21 | CPU (Mat, IPP) | 8 | 0.0119 | 67.1 | 0.004 | 0 / 1 / 1 / 1 / 0.1498 / 5 / 5 / 2 |
| 1280x720 | k=21 | CPU (Mat, sin IPP) | 8 | 0.0119 | 67.1 | 0.004 | 0 / 1 / 1 / 1 / 0.1498 / 5 / 5 / 2 |
| 1280x720 | k=31 | CPU (Mat, IPP) | 5 | 0.0108 | 67.7 | 0.001 | 0 / 1 / 1 / 1 / 0.0788 / 4 / 4 / 2 |
| 1280x720 | k=31 | CPU (Mat, sin IPP) | 5 | 0.0108 | 67.7 | 0.001 | 0 / 1 / 1 / 1 / 0.0788 / 4 / 4 / 2 |
| 1280x720 | d=5 | CPU (Mat, IPP) | 16 | 0.5378 | 46.5 | 6.602 | 0 / 1 / 1 / 2 / 0.3007 / 12 / 12 / 12 |
| 1280x720 | d=5 | CPU (Mat, sin IPP) | 13 | 0.0098 | 66.7 | 0.020 | 0 / 1 / 1 / 1 / 0.2952 / 15 / 15 / 10 |
| 1280x720 | d=15 | CPU (Mat, IPP) | 10 | 0.0138 | 66.1 | 0.011 | 0 / 1 / 1 / 2 / 0.3496 / 18 / 18 / 4 |
| 1280x720 | d=15 | CPU (Mat, sin IPP) | 10 | 0.0138 | 66.1 | 0.011 | 0 / 1 / 1 / 2 / 0.3496 / 18 / 18 / 4 |
| 1280x720 | d=25 | CPU (Mat, IPP) | 9 | 0.0146 | 65.9 | 0.010 | 0 / 1 / 1 / 2 / 0.3569 / 18 / 18 / 3 |
| 1280x720 | d=25 | CPU (Mat, sin IPP) | 9 | 0.0146 | 65.9 | 0.010 | 0 / 1 / 1 / 2 / 0.3569 / 18 / 18 / 3 |
| 1280x720 | carga maxima (k=31, d=25) | CPU (Mat, IPP) | 3 | 0.0131 | 67.0 | 0.000 | 0 / 1 / 1 / 2 / 0.0860 / 3 / 3 / 1 |
| 1280x720 | carga maxima (k=31, d=25) | CPU (Mat, sin IPP) | 3 | 0.0131 | 67.0 | 0.000 | 0 / 1 / 1 / 2 / 0.0860 / 3 / 3 / 1 |
| 1280x720 | mediana 7 (sin version OpenCL) | CPU (Mat, IPP) | 10 | 0.0097 | 67.6 | 0.009 | 0 / 1 / 1 / 2 / 0.2398 / 11 / 11 / 5 |
| 1280x720 | mediana 7 (sin version OpenCL) | CPU (Mat, sin IPP) | 10 | 0.0097 | 67.6 | 0.009 | 0 / 1 / 1 / 2 / 0.2398 / 11 / 11 / 5 |
| 1280x720 | solo eco (sin boceto) | CPU (Mat, IPP) | 0 | 0.0000 | inf | 0.000 | - / - / - / - / - / - / - / 0 |
| 1280x720 | solo eco (sin boceto) | CPU (Mat, sin IPP) | 0 | 0.0000 | inf | 0.000 | - / - / - / - / - / - / - / 0 |
| 1280x720 | defecto a ritmo de camara (30 FPS) | CPU (Mat, IPP) | 12 | 0.0125 | 66.4 | 0.012 | 0 / 1 / 1 / 1 / 0.2517 / 9 / 9 / 5 |
| 1280x720 | defecto a ritmo de camara (30 FPS) | CPU (Mat, sin IPP) | 12 | 0.0125 | 66.4 | 0.012 | 0 / 1 / 1 / 1 / 0.2517 / 9 / 9 / 5 |
| 1920x1080 | defecto (k=11, d=9) | CPU (Mat, IPP) | 12 | 0.0108 | 67.1 | 0.011 | 0 / 1 / 1 / 2 / 0.3624 / 18 / 18 / 6 |
| 1920x1080 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 12 | 0.0108 | 67.1 | 0.011 | 0 / 1 / 1 / 2 / 0.3624 / 18 / 18 / 6 |

## Perfil por etapa (ms por fotograma, con `cv::ocl::finish()` al final de cada etapa)

| Resolución | Configuración | Pipeline | gris | CLAHE | mediana | bilateral | DoG | trazo | dilatacion | papel | eco | suma |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 640x480 | defecto (k=11, d=9) | CPU (Mat, IPP) | 0.12 | 0.41 | 0.51 | 15.99 | 4.52 | 0.22 | 0.05 | 0.46 | 1.57 | 23.86 |
| 640x480 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 0.11 | 0.29 | 0.52 | 2.00 | 4.33 | 0.20 | 0.05 | 0.45 | 1.62 | 9.56 |
| 640x480 | defecto (k=11, d=9) | OpenCL (UMat) | 0.02 | 0.09 | 0.03 | 0.19 | 0.12 | 0.13 | 0.06 | 0.14 | 0.34 | 1.11 |
| 640x480 | carga maxima (k=31, d=25) | CPU (Mat, IPP) | 0.13 | 0.30 | 0.51 | 123.76 | 5.00 | 0.21 | 0.06 | 0.46 | 1.55 | 131.99 |
| 640x480 | carga maxima (k=31, d=25) | CPU (Mat, sin IPP) | 0.12 | 0.31 | 0.52 | 17.54 | 5.65 | 0.22 | 0.06 | 0.45 | 1.54 | 26.42 |
| 640x480 | carga maxima (k=31, d=25) | OpenCL (UMat) | 0.02 | 0.08 | 0.04 | 0.68 | 0.63 | 0.12 | 0.06 | 0.14 | 0.33 | 2.10 |
| 640x480 | mediana 7 (sin version OpenCL) | CPU (Mat, IPP) | 0.12 | 0.32 | 7.99 | 14.25 | 3.82 | 0.21 | 0.06 | 0.49 | 1.55 | 28.81 |
| 640x480 | mediana 7 (sin version OpenCL) | CPU (Mat, sin IPP) | 0.12 | 0.28 | 8.05 | 2.02 | 4.15 | 0.19 | 0.05 | 0.42 | 1.50 | 16.79 |
| 640x480 | mediana 7 (sin version OpenCL) | OpenCL (UMat) | 0.39 | 0.54 | 9.18 | 0.67 | 0.18 | 0.15 | 0.09 | 0.34 | 2.91 | 14.46 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat, IPP) | 0.25 | 0.78 | 1.12 | 42.75 | 11.39 | 0.70 | 0.14 | 1.41 | 5.51 | 64.06 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 0.25 | 0.79 | 1.14 | 4.46 | 12.17 | 0.72 | 0.15 | 1.42 | 6.02 | 27.12 |
| 1280x720 | defecto (k=11, d=9) | OpenCL (UMat) | 0.04 | 0.11 | 0.08 | 0.26 | 0.15 | 0.15 | 0.07 | 0.28 | 0.98 | 2.13 |
| 1280x720 | carga maxima (k=31, d=25) | CPU (Mat, IPP) | 0.25 | 0.78 | 1.12 | 376.30 | 13.95 | 0.66 | 0.14 | 1.38 | 5.40 | 400.01 |
| 1280x720 | carga maxima (k=31, d=25) | CPU (Mat, sin IPP) | 0.25 | 0.78 | 1.12 | 37.92 | 14.49 | 0.74 | 0.15 | 1.41 | 5.75 | 62.62 |
| 1280x720 | carga maxima (k=31, d=25) | OpenCL (UMat) | 0.03 | 0.15 | 0.08 | 1.64 | 0.94 | 0.16 | 0.08 | 0.29 | 0.95 | 4.32 |
| 1280x720 | mediana 7 (sin version OpenCL) | CPU (Mat, IPP) | 0.25 | 0.85 | 24.36 | 42.53 | 11.48 | 0.71 | 0.14 | 1.39 | 5.53 | 87.25 |
| 1280x720 | mediana 7 (sin version OpenCL) | CPU (Mat, sin IPP) | 0.24 | 0.80 | 24.63 | 4.33 | 12.03 | 0.84 | 0.16 | 1.45 | 5.57 | 50.05 |
| 1280x720 | mediana 7 (sin version OpenCL) | OpenCL (UMat) | 0.45 | 1.20 | 26.87 | 1.09 | 0.31 | 1.39 | 0.17 | 0.86 | 6.19 | 38.54 |
| 1920x1080 | defecto (k=11, d=9) | CPU (Mat, IPP) | 0.41 | 1.75 | 2.08 | 20.64 | 25.26 | 2.10 | 0.28 | 3.05 | 15.49 | 71.06 |
| 1920x1080 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 0.40 | 1.71 | 2.08 | 9.06 | 25.64 | 2.16 | 0.29 | 3.02 | 15.85 | 60.21 |
| 1920x1080 | defecto (k=11, d=9) | OpenCL (UMat) | 0.05 | 0.44 | 0.16 | 0.91 | 0.23 | 0.35 | 0.14 | 0.46 | 1.59 | 4.34 |
