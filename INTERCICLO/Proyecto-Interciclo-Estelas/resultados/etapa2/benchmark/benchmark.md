# Benchmark del pipeline dual: CPU (cv::Mat) vs OpenCL (cv::UMat)

Generado por `vision.bin --benchmark`. Todos los valores son mediciones de esta ejecución.

- OpenCV 4.14.0; CPU con 8 hilos (TBB (ver 2023.1 interface 12190))
- OpenCL: NVIDIA GeForce RTX 3060 Laptop GPU | OpenCL 3.0 CUDA | driver 620.70.06 | 30 unidades de cómputo | 5825 MB
- Activar OpenCL (runtime, contexto, cola): 274.1 ms; RAM del proceso 127.3 -> 321.5 MB; VRAM del proceso 112 MB
- Entrada: `/home/josue/vision-computador/librerias/src/opencv/samples/data/vtest.avi`. Fotogramas: 40 distintos, cargados en RAM antes de medir (768x576, reescalados a cada resolución). Los tres pipelines reciben los mismos fotogramas y parámetros.
- Por configuración y pipeline: calentamiento de max(30 fotogramas, capacidad del búfer, 1 s), 100 fotogramas medidos, 20 para el perfil y 30 para la equivalencia.
- Tiempos en ms por fotograma (mediana). CPU total = procesar(). OpenCL total = subida + núcleo + bajada, cada parte cerrada con `cv::ocl::finish()`.
- S núcleo = T_CPU / T_núcleo,OpenCL y S total = T_CPU / (T_subida + T_núcleo + T_bajada), con T_CPU = la CPU más rápida de las dos (con o sin IPP). FPS = 1000 / media del tiempo total.
- GPU al medir: estado de energía, reloj SM y generación PCIe según nvidia-smi al terminar cada medición.
- "A ritmo de cámara": cada fotograma empieza 33,3 ms después del anterior, como en la aplicación con una cámara de 30 FPS; entre fotogramas la CPU y la GPU quedan ociosas. Las demás filas procesan fotogramas seguidos.

## Tiempos por fotograma y speedup

| Resolución | Configuración | CPU con IPP | CPU sin IPP | OpenCL subida | OpenCL núcleo | OpenCL bajada | OpenCL total | FPS mejor CPU | FPS OpenCL | S núcleo | S total | S total vs CPU por defecto | 1.er fotograma OpenCL | Núcleos CPU ocupados (IPP / sin IPP / OpenCL) | GPU al medir |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 640x480 | defecto (k=11, d=9) | 22.17 | 9.56 | 0.23 | 0.97 | 0.21 | 1.43 | 103.4 | 679.4 | 9.9x | 6.7x | 15.5x | 26.8 ms | 1.7 / 3.8 / 2.2 | P0 2010 MHz PCIe gen4 |
| 640x480 | k=5 | 19.14 | 6.54 | 0.23 | 0.92 | 0.22 | 1.37 | 150.4 | 702.4 | 7.1x | 4.8x | 13.9x | 9.1 ms | 1.8 / 5.1 / 2.2 | P0 1995 MHz PCIe gen4 |
| 640x480 | k=21 | 22.56 | 10.58 | 0.23 | 1.15 | 0.22 | 1.61 | 93.6 | 610.5 | 9.2x | 6.6x | 14.0x | 11.9 ms | 1.7 / 3.5 / 2.2 | P0 1995 MHz PCIe gen4 |
| 640x480 | k=31 | 23.37 | 10.79 | 0.23 | 1.48 | 0.22 | 1.95 | 92.3 | 428.8 | 7.3x | 5.5x | 12.0x | 15.0 ms | 1.7 / 3.5 / 2.1 | P0 1995 MHz PCIe gen4 |
| 640x480 | d=5 | 8.89 | 7.96 | 0.23 | 0.97 | 0.22 | 1.42 | 125.0 | 692.3 | 8.2x | 5.6x | 6.3x | 7.1 ms | 2.8 / 3.7 / 2.2 | P0 1995 MHz PCIe gen4 |
| 640x480 | d=15 | 52.00 | 13.54 | 0.23 | 0.92 | 0.21 | 1.37 | 71.9 | 713.1 | 14.7x | 9.9x | 38.0x | 8.6 ms | 1.3 / 3.9 / 2.2 | P0 1987 MHz PCIe gen4 |
| 640x480 | d=25 | 134.07 | 25.19 | 0.23 | 1.14 | 0.21 | 1.59 | 39.8 | 619.3 | 22.0x | 15.8x | 84.3x | 13.2 ms | 1.1 / 4.1 / 2.2 | P0 1867 MHz PCIe gen4 |
| 640x480 | carga maxima (k=31, d=25) | 137.06 | 26.48 | 0.23 | 1.44 | 0.22 | 1.89 | 37.2 | 515.5 | 18.4x | 14.0x | 72.6x | 12.7 ms | 1.1 / 3.9 / 2.1 | P0 1905 MHz PCIe gen4 |
| 640x480 | mediana 7 (sin version OpenCL) | 28.94 | 16.90 | 0.75 | 12.10 | 0.64 | 13.52 | 58.7 | 71.5 | 1.4x | 1.3x | 2.1x | 16.3 ms | 1.6 / 2.8 / 2.0 | P5 442 MHz PCIe gen2 |
| 640x480 | solo eco (sin boceto) | 1.21 | 1.20 | 0.23 | 0.34 | 0.22 | 0.78 | 816.4 | 1251.5 | 3.6x | 1.5x | 1.5x | 4.7 ms | 1.0 / 1.0 / 2.1 | P0 1995 MHz PCIe gen4 |
| 640x480 | defecto a ritmo de camara (30 FPS) | 21.36 | 8.98 | 1.44 | 6.18 | 1.20 | 8.83 | 111.1 | 109.8 | 1.5x | 1.0x | 2.4x | 7.2 ms | 1.1 / 1.1 / 1.3 | P8 210 MHz PCIe gen1 |
| 1280x720 | defecto (k=11, d=9) | 64.21 | 25.73 | 0.58 | 1.91 | 0.49 | 2.99 | 37.7 | 325.9 | 13.4x | 8.6x | 21.5x | 18.7 ms | 1.4 / 3.0 / 2.1 | P0 1995 MHz PCIe gen4 |
| 1280x720 | k=5 | 56.17 | 18.10 | 0.58 | 1.87 | 0.49 | 2.94 | 53.1 | 334.1 | 9.7x | 6.2x | 19.1x | 18.2 ms | 1.4 / 3.9 / 2.1 | P0 1987 MHz PCIe gen4 |
| 1280x720 | k=21 | 66.52 | 28.74 | 0.58 | 2.14 | 0.49 | 3.22 | 34.4 | 305.7 | 13.4x | 8.9x | 20.7x | 23.9 ms | 1.4 / 2.9 / 2.1 | P0 1987 MHz PCIe gen4 |
| 1280x720 | k=31 | 65.24 | 28.84 | 0.58 | 2.63 | 0.49 | 3.72 | 34.4 | 262.6 | 10.9x | 7.8x | 17.5x | 24.9 ms | 1.4 / 2.9 / 2.1 | P0 1987 MHz PCIe gen4 |
| 1280x720 | d=5 | 28.35 | 23.42 | 0.58 | 1.88 | 0.49 | 2.95 | 42.3 | 333.1 | 12.5x | 7.9x | 9.6x | 17.4 ms | 1.8 / 2.6 / 2.1 | P0 1995 MHz PCIe gen4 |
| 1280x720 | d=15 | 147.21 | 34.16 | 0.58 | 2.00 | 0.49 | 3.07 | 28.6 | 320.7 | 17.0x | 11.1x | 48.0x | 21.8 ms | 1.2 / 3.9 / 2.1 | P0 1920 MHz PCIe gen4 |
| 1280x720 | d=25 | 398.66 | 61.35 | 0.59 | 3.09 | 0.49 | 4.21 | 16.3 | 223.7 | 19.8x | 14.6x | 94.6x | 30.6 ms | 1.1 / 5.0 / 1.9 | P0 1830 MHz PCIe gen4 |
| 1280x720 | carga maxima (k=31, d=25) | 392.84 | 62.53 | 0.58 | 3.48 | 0.49 | 4.56 | 15.8 | 215.2 | 18.0x | 13.7x | 86.1x | 33.4 ms | 1.1 / 4.8 / 2.1 | P0 1822 MHz PCIe gen4 |
| 1280x720 | mediana 7 (sin version OpenCL) | 84.84 | 48.97 | 2.07 | 36.59 | 1.74 | 40.41 | 20.4 | 24.4 | 1.3x | 1.2x | 2.1x | 49.1 ms | 1.3 / 2.1 / 2.0 | P5 525 MHz PCIe gen2 |
| 1280x720 | solo eco (sin boceto) | 5.25 | 5.19 | 0.58 | 0.98 | 0.49 | 2.05 | 182.6 | 483.3 | 5.3x | 2.5x | 2.6x | 13.5 ms | 1.0 / 1.0 / 2.1 | P0 1995 MHz PCIe gen4 |
| 1280x720 | defecto a ritmo de camara (30 FPS) | 62.94 | 25.39 | 2.09 | 9.63 | 1.74 | 13.47 | 39.2 | 66.9 | 2.6x | 1.9x | 4.7x | 20.8 ms | 1.4 / 2.4 / 1.4 | P5 547 MHz PCIe gen2 |
| 1920x1080 | defecto (k=11, d=9) | 71.08 | 58.90 | 1.26 | 3.92 | 1.06 | 6.22 | 16.8 | 158.6 | 15.0x | 9.5x | 11.4x | 40.7 ms | 3.1 / 2.7 / 2.0 | P0 1980 MHz PCIe gen4 |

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
| 640x480 | defecto (k=11, d=9) | CPU (Mat, IPP) | 0.12 | 0.28 | 0.51 | 14.86 | 3.97 | 0.23 | 0.06 | 0.46 | 1.54 | 22.02 |
| 640x480 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 0.12 | 0.29 | 0.52 | 2.05 | 4.37 | 0.21 | 0.06 | 0.44 | 1.57 | 9.64 |
| 640x480 | defecto (k=11, d=9) | OpenCL (UMat) | 0.02 | 0.08 | 0.06 | 0.19 | 0.11 | 0.12 | 0.06 | 0.14 | 0.34 | 1.12 |
| 640x480 | carga maxima (k=31, d=25) | CPU (Mat, IPP) | 0.13 | 0.29 | 0.53 | 128.53 | 5.20 | 0.23 | 0.06 | 0.48 | 1.57 | 137.02 |
| 640x480 | carga maxima (k=31, d=25) | CPU (Mat, sin IPP) | 0.11 | 0.29 | 0.51 | 17.17 | 5.63 | 0.23 | 0.06 | 0.45 | 1.53 | 25.98 |
| 640x480 | carga maxima (k=31, d=25) | OpenCL (UMat) | 0.02 | 0.07 | 0.04 | 0.62 | 0.63 | 0.12 | 0.06 | 0.13 | 0.34 | 2.04 |
| 640x480 | mediana 7 (sin version OpenCL) | CPU (Mat, IPP) | 0.13 | 0.29 | 8.00 | 14.20 | 3.79 | 0.20 | 0.05 | 0.44 | 1.52 | 28.62 |
| 640x480 | mediana 7 (sin version OpenCL) | CPU (Mat, sin IPP) | 0.12 | 0.28 | 8.09 | 2.03 | 4.16 | 0.19 | 0.05 | 0.43 | 1.52 | 16.90 |
| 640x480 | mediana 7 (sin version OpenCL) | OpenCL (UMat) | 0.39 | 0.19 | 9.27 | 0.70 | 0.20 | 0.15 | 0.10 | 1.11 | 2.82 | 14.92 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat, IPP) | 0.24 | 0.79 | 1.12 | 43.07 | 11.60 | 0.80 | 0.15 | 1.47 | 6.64 | 65.86 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 0.24 | 0.79 | 1.14 | 4.38 | 12.05 | 0.70 | 0.14 | 1.42 | 5.56 | 26.42 |
| 1280x720 | defecto (k=11, d=9) | OpenCL (UMat) | 0.03 | 0.09 | 0.08 | 0.28 | 0.16 | 0.16 | 0.07 | 0.28 | 0.98 | 2.14 |
| 1280x720 | carga maxima (k=31, d=25) | CPU (Mat, IPP) | 0.24 | 0.78 | 1.13 | 375.51 | 13.87 | 0.64 | 0.14 | 1.40 | 5.65 | 399.35 |
| 1280x720 | carga maxima (k=31, d=25) | CPU (Mat, sin IPP) | 0.24 | 0.78 | 1.15 | 39.21 | 15.11 | 0.68 | 0.15 | 1.41 | 5.54 | 64.27 |
| 1280x720 | carga maxima (k=31, d=25) | OpenCL (UMat) | 0.04 | 0.15 | 0.09 | 1.57 | 0.97 | 0.25 | 0.08 | 0.29 | 0.95 | 4.37 |
| 1280x720 | mediana 7 (sin version OpenCL) | CPU (Mat, IPP) | 0.24 | 1.00 | 24.10 | 41.92 | 11.25 | 0.73 | 0.15 | 1.46 | 6.13 | 86.99 |
| 1280x720 | mediana 7 (sin version OpenCL) | CPU (Mat, sin IPP) | 0.25 | 0.82 | 24.37 | 4.27 | 11.82 | 0.68 | 0.14 | 1.37 | 5.55 | 49.27 |
| 1280x720 | mediana 7 (sin version OpenCL) | OpenCL (UMat) | 0.46 | 1.31 | 28.23 | 1.12 | 0.36 | 1.17 | 0.19 | 1.43 | 6.38 | 40.65 |
| 1920x1080 | defecto (k=11, d=9) | CPU (Mat, IPP) | 0.40 | 1.78 | 2.09 | 20.96 | 25.06 | 2.12 | 0.29 | 3.10 | 14.94 | 70.74 |
| 1920x1080 | defecto (k=11, d=9) | CPU (Mat, sin IPP) | 0.40 | 1.72 | 2.07 | 8.66 | 24.79 | 2.00 | 0.25 | 3.04 | 14.73 | 57.66 |
| 1920x1080 | defecto (k=11, d=9) | OpenCL (UMat) | 0.05 | 0.55 | 0.17 | 0.81 | 0.23 | 0.36 | 0.14 | 0.40 | 1.70 | 4.41 |
