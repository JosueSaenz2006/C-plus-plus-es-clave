# Benchmark en Android: CPU (cv::Mat) vs OpenCL (cv::UMat)

Generado por la app (botón Benchmark). Todos los valores son mediciones de esta ejecución.

- OpenCV 4.14.0; CPU con 8 hilos (TBB (ver 2022.1 interface 12150)); IPP no disponible
- OpenCL: no disponible (OpenCV no encontró el runtime OpenCL)
- Entrada: los 30 últimos fotogramas de la cámara (480x640), reescalados a cada resolución; parámetros por defecto, iguales a las filas "defecto" del benchmark del escritorio.
- Por pipeline: calentamiento de max(30 fotogramas, capacidad del búfer, 1 s) fuera de la medición y 100 fotogramas medidos.
- Tiempos en ms por fotograma (mediana). OpenCL total = subida + núcleo + bajada, cada parte cerrada con `cv::ocl::finish()`. FPS = 1000 / media del total.
- Sin dispositivo OpenCL: solo se mide la CPU.

## Tiempos por fotograma

| Resolución | Configuración | Pipeline | 1.er fotograma | Subida | Núcleo | Bajada | Total | Total p95 | FPS | Núcleos CPU | RAM (MB) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 640x480 | defecto (k=11, d=9) | CPU (Mat) | 19.6 | 0.00 | 18.45 | 0.00 | 18.45 | 18.99 | 54.0 | 5.6 | 352 |
| 1280x720 | defecto (k=11, d=9) | CPU (Mat) | 47.2 | 0.00 | 51.73 | 0.00 | 51.73 | 54.03 | 19.6 | 5.8 | 443 |
| 640x480 | defecto a ritmo de camara (30 FPS) | CPU (Mat) | 21.8 | 0.00 | 21.45 | 0.00 | 21.45 | 24.29 | 46.3 | 3.1 | 306 |

## Perfil por etapa a 640x480 (ms por fotograma, 20 fotogramas, `cv::ocl::finish()` al final de cada etapa)

| Pipeline | gris | CLAHE | mediana | bilateral | DoG | trazo | dilatacion | papel | eco |
|---|---|---|---|---|---|---|---|---|---|
| CPU (Mat) | 0.13 | 0.44 | 0.20 | 5.43 | 8.23 | 0.30 | 0.07 | 0.87 | 2.79 |
