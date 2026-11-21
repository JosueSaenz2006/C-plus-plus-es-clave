# Benchmark en Android: CPU (cv::Mat) vs OpenCL (cv::UMat)

Generado por la app (botón Benchmark). Todos los valores son mediciones de esta ejecución.

- OpenCV 4.14.0; CPU con 4 hilos (TBB (ver 2022.1 interface 12150)); IPP activo
- OpenCL: no disponible (OpenCV no encontró el runtime OpenCL)
- Entrada: los 30 últimos fotogramas de la cámara (640x480), reescalados a cada resolución; parámetros por defecto, iguales a las filas "defecto" del benchmark del escritorio.
- Por pipeline: calentamiento de max(30 fotogramas, capacidad del búfer, 1 s) fuera de la medición y 100 fotogramas medidos.
- Tiempos en ms por fotograma (mediana). OpenCL total = subida + núcleo + bajada, cada parte cerrada con `cv::ocl::finish()`. FPS = 1000 / media del total.
- Sin dispositivo OpenCL: solo se mide la CPU.

## Tiempos por fotograma

| Resolución | Configuración | Pipeline | 1.er fotograma | Subida | Núcleo | Bajada | Total | Total p95 | FPS | Núcleos CPU | RAM (MB) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 640x480 | defecto (k=11, d=9) | CPU (Mat) | 50.4 | 0.00 | 18.28 | 0.00 | 18.28 | 35.34 | 47.1 | 1.4 | 325 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat) | 56.8 | 0.00 | 58.87 | 0.12 | 58.98 | 71.13 | 16.3 | 1.2 | 400 |
| 640x480 | defecto a ritmo de camara (30 FPS) | CPU (Mat) | 19.6 | 0.00 | 17.86 | 0.00 | 17.86 | 21.09 | 54.9 | 0.8 | 326 |

## Perfil por etapa a 640x480 (ms por fotograma, 20 fotogramas, `cv::ocl::finish()` al final de cada etapa)

| Pipeline | gris | CLAHE | mediana | bilateral | DoG | trazo | dilatacion | papel | eco |
|---|---|---|---|---|---|---|---|---|---|
| CPU (Mat) | 0.14 | 0.45 | 0.69 | 10.02 | 2.48 | 0.32 | 0.06 | 0.51 | 3.36 |
