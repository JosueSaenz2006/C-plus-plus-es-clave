# Librería nativa de la app (Etapa 4). Misma estructura del tutorial: find_package de OpenCV, add_library SHARED y
# target_link_libraries con android y log. Dos diferencias:
#   - OpenCV_DIR llega desde Gradle (opencv.dir en local.properties), no como una ruta absoluta escrita aquí.
#   - Se enlaza el componente opencv_java (libopencv_java4.so, la misma librería que carga OpenCVLoader.initLocal()),
#     como en los ejemplos oficiales del SDK. Con find_package(OpenCV) sin componentes se enlazarían los módulos estáticos
#     y el proceso tendría dos copias de OpenCV, cada una con su propio estado OpenCL.
cmake_minimum_required(VERSION 3.22.1)

project("estelas")

find_package(OpenCV REQUIRED COMPONENTS opencv_java)

# Núcleo compartido con el escritorio: se compilan los mismos archivos de la carpeta del proyecto, sin copiarlos.
get_filename_component(NUCLEO ${CMAKE_CURRENT_SOURCE_DIR}/../../../../.. REALPATH)

add_library(${CMAKE_PROJECT_NAME} SHARED
        native-lib.cpp
        ProcesadorAndroid.cpp
        ${NUCLEO}/EcoBoceto.cpp
        ${NUCLEO}/Rendimiento.cpp
        ${NUCLEO}/Utilidades.cpp)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${NUCLEO})
target_compile_features(${CMAKE_PROJECT_NAME} PRIVATE cxx_std_17)
# Los mensajes de CV_Assert (__FILE__) usan rutas relativas: el APK no lleva rutas de este equipo.
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -Wall -Wextra -ffile-prefix-map=${NUCLEO}/=
        -ffile-prefix-map=${OpenCV_DIR}/=OpenCV-android-sdk/sdk/native/jni/)

target_link_libraries(${CMAKE_PROJECT_NAME}
        ${OpenCV_LIBS}
        android
        log)
