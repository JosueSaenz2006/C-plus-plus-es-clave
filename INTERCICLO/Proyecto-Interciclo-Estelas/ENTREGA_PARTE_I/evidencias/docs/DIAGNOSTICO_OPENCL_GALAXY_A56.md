# Eco Boceto experimental con OpenCL en el Galaxy A56

## Diagnóstico del APK estable

El Galaxy A56 SM-A566E se identificó por USB con Android API 37 y ABI arm64-v8a. El archivo público del fabricante, /vendor/etc/public.libraries.txt, declara libOpenCL.so. ADB verificó 50 536 bytes para /vendor/lib64/libOpenCL.so y 70 012 152 bytes para /vendor/lib64/libSGPUOpenCL.so. El manifiesto declara la biblioteca pública para que el proceso Android tenga acceso a ella. [Android Developers y uses-native-library](https://developer.android.com/guide/topics/manifest/uses-native-library-element)

El APK estable conserva el SHA-256 78abac0d1c3a57814de7271ee2fd3509d19985f733d8ae90b74609d112f0fc6d. Al inspeccionar su libopencv_java4.so, aparece el literal «OpenCV build without OpenCL support». OpenCV desactiva OpenCL de manera predeterminada en sus compilaciones Android. Eso explica por qué ese APK no podía habilitar OpenCL en un teléfono cuyo runtime sí puede ejecutar un kernel. [Guía de OpenCV para Android y OpenCL](https://docs.opencv.org/4.12.0/d7/dbd/tutorial_android_ocl_intro.html)

## Prueba del runtime de Samsung

La sonda es una NativeActivity propia, con identificador ups.giiata.estelas.openclprobe y sin permisos de cámara. Ejecutó dlopen en el proceso de la aplicación, encontró una plataforma Samsung Mobile GPU Platform y una Samsung Xclipse 540 con OpenCL 3.0. La API informa 2 unidades de cómputo y tamaño máximo de grupo 1024. La cola se creó explícitamente para el dispositivo de tipo GPU. La suma arrojó 256 de 256 enteros exactos y el evento OpenCL informó 9 844 ns para ese kernel. Ese valor corresponde a una sola ejecución de la sonda. [API OpenCL de Khronos](https://registry.khronos.org/OpenCL/specs/unified/html/OpenCL_API.html)

- [Código de la sonda](../../codigo/android/opencl_probe/probe.cpp)
- [Salida de la sonda en el teléfono](../resultados/app_eco_boceto/opencl_android_experimental/prueba_runtime_samsung.txt)

## Compilación experimental

El SDK experimental usa OpenCV 4.14.0, ABI arm64-v8a, API nativa 24, NDK 30.0.16248370 y una sola libopencv_java4.so con las dependencias de OpenCV enlazadas estáticamente. OpenCL se carga dinámicamente desde Android. La configuración conserva TBB 2022.1 y KleidiCV 26.03. Se incluyó videoio porque NativeCameraView del SDK importa esas clases Java. Las dos ediciones preexistentes de FFmpeg se conservaron en el repositorio fuente de OpenCV.

La variante experimental usa ups.giiata.estelas.opencl. El núcleo artístico de EcoBoceto.cpp y EcoBoceto.hpp es el del commit estable 9287bc481097af84951bfc3c8dd012b8aedf78ff. El código de medición alinea el inicio de ambas pasadas al mismo fotograma después del calentamiento. Los resultados históricos pertenecen a la versión estable.

## Alcance de OpenCL

La sonda y el kernel explícito de OpenCV comprueban ejecución en la GPU para esas operaciones. La T-API decide por operación. En el código de OpenCV 4.14, la ruta OpenCL de la mediana admite ventanas 3 y 5. Con 7, esa etapa cae en CPU y puede requerir sincronización o movimiento de datos. CLAHE, bilateral, DoG mediante filter2D y morfología tienen condiciones de despacho. Los tiempos de UMat representan la ruta completa, incluidos los fallbacks. La conversión de entrada de cámara, la preparación del lienzo y la conversión de salida usan Mat en la capa Android. [Despacho de mediana en OpenCV](https://github.com/opencv/opencv/blob/4.x/modules/imgproc/src/median_blur.dispatch.cpp)

El benchmark emplea 30 fotogramas sintéticos por resolución con semilla 42 y figuras en movimiento. En cada par CPU/OpenCL, ambas rutas reciben los mismos fotogramas, en el mismo orden. Cada ruta calienta al menos 30 fotogramas y un segundo, o más si lo requiere el búfer, y termina el calentamiento al cerrar un ciclo de entrada. Después procesa 60 fotogramas medidos. Se alterna el orden CPU/GPU por combinación. MAE y PSNR comparan 30 salidas desde el primer fotograma. Subida, procesamiento y lectura se separan con sincronización OpenCL. Los FPS sintéticos miden procesamiento. La presentación se observa aparte a través de la cámara y el indicador de la app. El estado térmico se registra antes y después de cada par. El valor 0 equivale a THERMAL_STATUS_NONE. La RAM es RSS del proceso y la CPU se expresa en núcleos equivalentes. No se estimó VRAM dedicada.

## Resultados en el Galaxy A56

Eco Boceto registró haveOpenCL=1 y useOpenCL=1. La prueba en la misma biblioteca JNI que usa la app seleccionó la Samsung Xclipse 540 y verificó los 256 enteros de un kernel de cv::ocl::Kernel con buffers UMat. La prueba independiente con el dispositivo OpenCL desactivado devolvió una imagen por CPU. [Kernel de Eco Boceto](../resultados/app_eco_boceto/opencl_android_experimental/prueba_kernel_opencv.txt)

| Resolución | Ajuste | CPU mediana ms | OpenCL mediana ms | CPU p95 ms | OpenCL p95 ms | CPU FPS | OpenCL FPS | CPU/OpenCL mediana |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| 640×480 | Preset | 18.32 | 72.70 | 21.54 | 82.38 | 53.16 | 14.82 | 0.25× |
| 640×480 | DoG 31 | 19.58 | 94.47 | 21.40 | 97.87 | 50.59 | 10.77 | 0.21× |
| 640×480 | Bilateral 25 | 63.09 | 58.26 | 69.47 | 62.34 | 15.99 | 17.49 | 1.08× |
| 640×480 | Mediana 7 | 17.92 | 50.54 | 19.71 | 74.92 | 55.47 | 18.53 | 0.35× |
| 1280×720 | Preset | 47.40 | 87.96 | 49.57 | 123.44 | 21.08 | 10.99 | 0.54× |
| 1280×720 | DoG 31 | 51.55 | 91.87 | 53.07 | 103.66 | 19.35 | 11.04 | 0.56× |
| 1280×720 | Bilateral 25 | 128.03 | 54.33 | 147.54 | 73.56 | 7.60 | 17.89 | 2.36× |
| 1280×720 | Mediana 7 | 49.33 | 109.66 | 53.44 | 138.48 | 20.06 | 9.09 | 0.45× |

OpenCL mejoró la mediana total del bilateral 25 en ambas resoluciones, 1.08× a 640×480 y 2.36× a 1280×720. La CPU obtuvo menor latencia en las otras seis combinaciones. El MAE abarcó 0.000728 a 0.001282 niveles, con PSNR de 75.01 a 77.73 dB. Android reportó estado térmico 0 antes y después de los ocho pares. El CSV conserva también los tiempos de subida, núcleo y bajada, uso de CPU y RAM de cada ejecución. Los resultados corresponden a una sesión con esta entrada sintética. [Benchmark completo](../resultados/app_eco_boceto/opencl_android_experimental/benchmark_sintetico.csv)

- [Compilación ARM64 y JNI](../resultados/app_eco_boceto/opencl_android_experimental/compilacion_opencv.txt)
- [Bibliotecas y hash del APK experimental](../resultados/app_eco_boceto/opencl_android_experimental/apk_experimental.txt)
- [Salida de la prueba de fallback](../resultados/app_eco_boceto/opencl_android_experimental/prueba_fallback.txt)

## Cámaras y FPS de presentación

Con permiso concedido manualmente, la prueba recibió fotogramas nuevos de la cámara trasera y la frontal, cambió CPU/OpenCL desde el panel y verificó que el control DoG aplica k=31. La cámara trasera se probó con el mismo preset en ambas rutas. En horizontal, la instrumentación autorizó una vista previa de 1280×720. La configuración normal de la app conserva el límite de 640×480.

| Cámara | Fotograma | Ajuste | Ruta | FPS de presentación |
|---|---|---|---|---:|
| trasera | 480×640 | Preset | CPU (Mat) | 29.5 |
| trasera | 480×640 | Preset | OpenCL (UMat) | 14.3 |
| trasera | 1280×720 | Preset | OpenCL (UMat) | 13.7 |
| trasera | 1280×720 | Preset | CPU (Mat) | 17.5 |
| frontal | 1280×720 | DoG 31 | OpenCL (UMat) | 10.8 |

Cada valor es una ventana de la telemetría de la app tras descartar los primeros 2,5 s de la transición. Los FPS de presentación cuentan fotogramas aceptados por la app y enviados a su vista previa. Los fotogramas de cámara se adquirieron en momentos distintos, así que los resultados en vivo se usan para validar la presentación. La comparación controlada de latencia y equivalencia es la del conjunto sintético. [Telemetría de las dos cámaras](../resultados/app_eco_boceto/opencl_android_experimental/camaras_directo.txt)

En la primera validación física pasaron 13 pruebas: benchmark, fallback, cámaras y 10 regresiones de JNI y movimiento. La evidencia de esas 13 pruebas está asociada al [APK experimental inicial](../resultados/app_eco_boceto/opencl_android_experimental/apk_experimental.txt). La regresión sintética obtuvo longitudes de estela de 0, 117 y 245 px con 1, 5 y 9 capas. [Regresiones Android](../resultados/app_eco_boceto/opencl_android_experimental/pruebas_regresion.txt) · [Pruebas sintéticas](../resultados/app_eco_boceto/opencl_android_experimental/pruebas_sinteticas.txt)

## Regresiones del cierre

- **Estable, resultados históricos:** 45/45 en escritorio y 31/31 Android en emulador.
- **Variante inicial en el Galaxy A56:** 13/13 pruebas físicas, con el benchmark de ocho comparaciones que se conserva.
- **Cierre experimental:** 45/45 en la nueva compilación de escritorio con OpenCV 4.14. En el Galaxy A56, 22/22 con el APK de cierre: las 21 regresiones pendientes y una repetición de la prueba experimental de ambas cámaras. Las bibliotecas nativas libopencv_java4.so y libestelas.so del APK de cierre coinciden byte a byte con las de la validación inicial.

La primera pasada detectó una carrera en Camera2 de OpenCV al pausar/recrear y una discrepancia entre la detección OpenCL en el hilo de prueba y la de la interfaz. El parche del SDK experimental espera los callbacks de Camera2 antes de liberar el dispositivo. La prueba de interfaz toma el resultado del control de la app una vez terminada su detección. Una segunda pasada mostró que la prueba de Atrás enviaba la tecla antes de que el diálogo de ayuda obtuviera el foco. La prueba ahora espera el foco y el cierre del diálogo. La corrección no cambia el algoritmo artístico ni los controles del backend.

[CTest experimental](../resultados/app_eco_boceto/opencl_android_experimental/regresion_escritorio_experimental.txt) · [Primer intento Android](../resultados/app_eco_boceto/opencl_android_experimental/regresion_android_primer_intento.txt) · [Segundo intento](../resultados/app_eco_boceto/opencl_android_experimental/regresion_android_segundo_intento.txt) · [Cierre Android](../resultados/app_eco_boceto/opencl_android_experimental/regresion_android_cierre.txt) · [Identidad del APK de cierre](../resultados/app_eco_boceto/opencl_android_experimental/apk_cierre.txt)

## Reproducción

Ejecutar desde la raíz del proyecto en el worktree experimental o desde `codigo/` del paquete académico. Usar el directorio de SDK generado solo en el `android/local.properties` de esta variante. El SDK original queda en su ubicación. CPU es la opción inicial y OpenCL se selecciona manualmente en el panel avanzado. Se reutilizan el JBR de Android Studio, las herramientas oficiales del SDK y el NDK instalados. Usar ADB por USB y confirmar el modelo del dispositivo antes de instalar.

~~~bash
sdk="$HOME/Android/Sdk"
ndk="$sdk/ndk/30.0.16248370"
src="$HOME/vision-computador/librerias/src/opencv"
base="$HOME/vision-computador/librerias/build/android-opencl-arm64"
tools="$sdk/build-tools/37.0.0"
adb="$sdk/platform-tools/adb"
export JAVA_HOME="$HOME/aplicaciones/android-studio/jbr"
export PATH="$JAVA_HOME/bin:$PATH"
export ANDROID_HOME="$sdk" ANDROID_SDK="$sdk"

"$adb" -d shell 'getprop ro.product.model; getprop ro.build.version.sdk; getprop ro.product.cpu.abi'
"$adb" -d shell 'grep -x libOpenCL.so /vendor/etc/public.libraries.txt'
# Sustituir esta ruta por la del APK original verificado.
apk_estable=/ruta/al/APK-arm64-estable.apk
sha256sum "$apk_estable"
unzip -p "$apk_estable" lib/arm64-v8a/libopencv_java4.so \
  | strings | rg 'OpenCV build without OpenCL support'

probe="$base/probe"
mkdir -p "$probe/lib/arm64-v8a"
"$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android24-clang++" \
  -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared -static-libstdc++ \
  -I"$src/3rdparty/include/opencl/1.2" android/opencl_probe/probe.cpp -landroid -llog -ldl \
  -o "$probe/lib/arm64-v8a/libopencl_probe.so"
"$tools/aapt2" link -o "$probe/unsigned.apk" -I "$sdk/platforms/android-37.0/android.jar" \
  --manifest android/opencl_probe/AndroidManifest.xml --min-sdk-version 24 --target-sdk-version 37
python3 - "$probe" <<'PY'
from pathlib import Path
from zipfile import ZipFile
import sys
base = Path(sys.argv[1])
library = 'lib/arm64-v8a/libopencl_probe.so'
with ZipFile(base / 'unsigned.apk', 'a') as apk:
    apk.write(base / library, library)
PY
"$tools/zipalign" -P 16 -f 4 "$probe/unsigned.apk" "$probe/aligned.apk"
# Introducir la contraseña del almacén local de depuración por entrada estándar.
"$tools/apksigner" sign --ks "$HOME/.android/debug.keystore" --ks-pass stdin \
  --out "$probe/eco-opencl-probe.apk" "$probe/aligned.apk"
"$adb" -d install "$probe/eco-opencl-probe.apk"
"$adb" -d shell am start -W -n ups.giiata.estelas.openclprobe/android.app.NativeActivity
"$adb" -d logcat -d -v raw -s EcoOpenCLProbe:I '*:S'
~~~

La inspección del APK estable se ejecuta con el archivo original, cuyo hash figura arriba. El paquete académico distribuye fuentes y pruebas textuales. Para compilar el SDK se usó el equivalente CMake de la opción --opencl que ofrece build_sdk.py, con un límite explícito de cinco trabajos.

~~~bash
python3 "$src/platforms/android/build_sdk.py" --help
cmake -S "$src" -B "$base/opencv" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_shared \
  -DANDROID_COMPILE_SDK_VERSION=37 -DANDROID_TARGET_SDK_VERSION=37 \
  -DCMAKE_INSTALL_PREFIX="$base/sdk-install" -DOPENCV_DOWNLOAD_PATH="$base/downloads" \
  -DCMAKE_BUILD_TYPE=Release -DINSTALL_CREATE_DISTRIB=ON -DBUILD_SHARED_LIBS=OFF \
  -DWITH_OPENCL=ON -DWITH_TBB=ON -DBUILD_TBB=ON -DWITH_IPP=OFF -DWITH_FFMPEG=OFF \
  -DBUILD_LIST=core,imgproc,imgcodecs,videoio,java -DBUILD_JAVA=ON -DBUILD_KOTLIN_EXTENSIONS=OFF \
  -DBUILD_TESTS=OFF -DBUILD_PERF_TESTS=OFF -DBUILD_EXAMPLES=OFF -DBUILD_DOCS=OFF \
  -DBUILD_ANDROID_EXAMPLES=OFF -DINSTALL_ANDROID_EXAMPLES=OFF
rg '^#define HAVE_(OPENCL|TBB)' "$base/opencv/cvconfig.h"
cmake --build "$base/opencv" --target opencv_java opencv_java_android_source_copy libprotobuf ade --parallel 5
cmake --install "$base/opencv" --strip
sed -i "s/getDefaultProguardFile('proguard-android.txt')/getDefaultProguardFile('proguard-android-optimize.txt')/" \
  "$base/sdk-install/sdk/build.gradle"
patch --forward -p1 -d "$base/sdk-install/sdk" < android/opencv-camera2-close.patch
printf 'sdk.dir=%s\nopencv.dir=%s\n' "$sdk" "$base/sdk-install/sdk" > android/local.properties
"$HOME/aplicaciones/gradle-9.6.0/bin/gradle" -p android --offline --no-daemon --max-workers=3 \
  :app:assembleDebug :app:assembleDebugAndroidTest
~~~

Se aplicó el cambio de ProGuard y el parche de cierre Camera2 solo al SDK generado. AGP 9.5 rechaza proguard-android.txt. El parche ordena el cierre de Camera2 para que los callbacks terminen antes de liberar el dispositivo. El primer intento de ensamblado mostró que la clase Java NativeCameraView necesita videoio. La instalación de CMake exporta además libprotobuf y ade, así que se construyeron para que el SDK instalado contenga todas las bibliotecas que declara. El SDK original, el APK estable y el historial publicado permanecen separados de esta compilación.

Instalar los dos APK experimentales con ADB, sin conceder permisos durante la instalación. Cada método se ejecuta en su propia invocación de la instrumentación. El fallback desactiva la selección del dispositivo OpenCL solo en ese proceso de prueba.

~~~bash
"$adb" -d install android/app/build/outputs/apk/debug/app-arm64-v8a-debug.apk
"$adb" -d install android/app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
runner=ups.giiata.estelas.opencl.test/androidx.test.runner.AndroidJUnitRunner
clase=ups.giiata.estelas.OpenCLExperimento
"$adb" -d shell am instrument -w -r -e class "$clase#kernelYBenchmarkSintetico" "$runner"
"$adb" -d shell am instrument -w -r -e class "$clase#fallbackConDispositivoDesactivado" "$runner"
"$adb" -d shell am instrument -w -r \
  -e class ups.giiata.estelas.ProcesadorTest,ups.giiata.estelas.EfectoEnMovimientoTest "$runner"
"$adb" -d logcat -d -v raw -s EstelasOCLExperimento:I Estelas:I '*:S'
~~~

Para probar ambas cámaras, abrir Eco Boceto OpenCL experimental en el teléfono, orientar la cámara a una escena neutra y conceder manualmente el permiso de cámara para esa aplicación. La prueba confirma que llegan fotogramas nuevos e informa las métricas de presentación de la app. No toma capturas.

~~~bash
"$adb" -d shell am start -W -n ups.giiata.estelas.opencl/ups.giiata.estelas.MainActivity
"$adb" -d shell am instrument -w -r -e class "$clase#camarasBackendYControlDeKernel" "$runner"
~~~

Para repetir las regresiones de cierre, instalar los dos APK de la variante y conceder manualmente el permiso de cámara. Luego ejecutar desde la misma sesión de shell.

~~~bash
cmake -S . -B "$base/regresion-escritorio" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DOpenCV_DIR="$HOME/vision-computador/librerias/opencv-4.14.0-cuda/lib/cmake/opencv4"
cmake --build "$base/regresion-escritorio" --parallel 4
ctest --test-dir "$base/regresion-escritorio" --output-on-failure -j 2
"$adb" -d shell am instrument -w -r \
  -e class "ups.giiata.estelas.CicloDeVidaTest,ups.giiata.estelas.InterfazTest,ups.giiata.estelas.CambioDeCamaraTest,$clase#camarasBackendYControlDeKernel" "$runner"
~~~
