# Reproducción portable de escritorio y Android

## Escritorio Linux
Requiere C++17, CMake, OpenCV (core, imgproc, highgui, videoio, imgcodecs); viz es opcional y requiere OpenCV compilado con VTK.
OpenCL requiere controlador y runtime OpenCL compatibles, no solamente que UMat compile.

Desde codigo/:
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
    (cd build && ctest --output-on-failure -j4)

Modo cámara (requiere cámara conectada):
    ./build/vision.bin --opencl

Modo video de ejemplo: ./build/vision.bin /ruta/a/video.avi --opencl
Para forzar NVIDIA PRIME cuando su equipo lo permita:
    __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin /ruta/a/video.avi --opencl

## Android
Requisitos: JDK 17 o superior (se usó el JBR de Android Studio), Android SDK con NDK 30.0.16248370 y CMake 3.22.1, y el OpenCV Android SDK 4.14, descargado aparte.
La [reproducción Android con OpenCL](evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md)
explica cómo generar un SDK independiente y aplicar la corrección Camera2 solo a esa copia.
Crear codigo/android/local.properties con sdk.dir apuntando al Android SDK y opencv.dir
al directorio sdk del OpenCV experimental. Usar Gradle 9.6.0 desde codigo/android.
El identificador de depuración de la variante es ups.giiata.estelas.opencl y se instala por separado.

## Evidencia y límites
El video de archivo y las pruebas sintéticas son alternativas para demostrar sin webcam, no sustituyen validación física.
El emulador Android 16 no expone OpenCL; no atribuirle aceleración GPU.
El Galaxy A56 se midió en CPU con la versión estable (§9.6) y con ambos backends en la variante experimental (§9.8).
