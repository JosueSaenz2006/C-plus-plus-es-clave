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
Con AGP 9, el build.gradle de ese SDK debe usar proguard-android-optimize.txt (ver evidencias/docs/ETAPA4_ANDROID.md).
Crear codigo/android/local.properties (no se versiona porque depende del equipo) con dos líneas:
    sdk.dir=/ruta/al/Android/Sdk
    opencv.dir=/ruta/al/OpenCV-android-sdk/sdk
Desde codigo/android: ./gradlew assembleDebug; luego adb install -r con el APK de la ABI correcta.
Pruebas instrumentadas, con un emulador o un teléfono conectado: ./gradlew connectedDebugAndroidTest
En emulador x86_64: instalar apk/app-x86_64-debug.apk.
En teléfono ARM64: instalar apk/app-arm64-v8a-debug.apk; aceptar permisos de cámara.

## Evidencia y límites
El video de archivo y las pruebas sintéticas son alternativas para demostrar sin webcam, no sustituyen validación física.
El emulador Android 16 no expone OpenCL; no atribuirle aceleración GPU.
Los datos de teléfono físico son de un Samsung Galaxy A56 (Android 17), solo en CPU: OpenCV no encontró allí un runtime OpenCL utilizable (INFORME_PARTE_I.md, sección 9.6).
