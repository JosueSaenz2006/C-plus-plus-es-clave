cmake_minimum_required(VERSION 3.16)
project(vision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Versión principal: OpenCV 4.14 compilado según el tutorial del docente. Como en sus CMakeLists se indica la
# ruta de instalación, pero solo si existe; si no, find_package usa el OpenCV del sistema (5.0 en CachyOS).
# Otra versión: cmake -S . -B build -DOpenCV_DIR=/usr/lib/cmake/opencv5
set(OPENCV_414_DIR "$ENV{HOME}/vision-computador/librerias/opencv-4.14.0-cuda/lib/cmake/opencv4")
if(NOT OpenCV_DIR AND EXISTS "${OPENCV_414_DIR}/OpenCVConfig.cmake")
  set(OpenCV_DIR "${OPENCV_414_DIR}")
endif()
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui videoio OPTIONAL_COMPONENTS viz)

# Etapa 3: vista 3D con cv::viz (VTK). Solo se usa la API de viz; sin ese módulo el proyecto compila igual y la
# aplicación muestra la ventana 2D.
if(OpenCV_viz_FOUND)
  message(STATUS "Vista 3D:        cv::viz disponible")
else()
  message(STATUS "Vista 3D:        NO (este OpenCV no tiene el modulo viz); se usara la ventana 2D")
endif()

message(STATUS "OpenCV version:  ${OpenCV_VERSION}")
message(STATUS "OpenCV include:  ${OpenCV_INCLUDE_DIRS}")
message(STATUS "OpenCV libs:     ${OpenCV_LIBS}")

# Aplicación (mismo nombre de ejecutable que en los ejemplos de clase) y pruebas automáticas
set(FUENTES_COMUNES Utilidades.cpp EcoBoceto.cpp Rendimiento.cpp Vista3D.cpp)
add_executable(vision.bin Principal.cpp ${FUENTES_COMUNES})
# Las pruebas compilan también la capa nativa de la app Android (Etapa 4), que no depende de JNI.
add_executable(pruebas.bin tests/Pruebas.cpp android/app/src/main/cpp/ProcesadorAndroid.cpp ${FUENTES_COMUNES})
target_include_directories(pruebas.bin PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/android/app/src/main/cpp)

foreach(objetivo vision.bin pruebas.bin)
  target_include_directories(${objetivo} PRIVATE ${OpenCV_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(${objetivo} PRIVATE ${OpenCV_LIBS})
  target_compile_options(${objetivo} PRIVATE -Wall -Wextra)
  if(OpenCV_viz_FOUND)
    target_compile_definitions(${objetivo} PRIVATE CON_VISTA_3D)
  endif()
endforeach()

# Cada prueba es un proceso aparte: ctest las puede correr en paralelo (ctest -j).
# Código 77 = prueba omitida (por ejemplo, sin códec para escribir vídeo o sin dispositivo OpenCL).
enable_testing()
foreach(id T01 T02 T03 T04 T05 T06 T07 T08 T09 T10 T11 T12 T13 T14 T15 T16 T17 T18 T19 T20 T21 T22 T23 T24 T25
        T26 T27 T28 T29 T30 T31 T32 T33 T34 T35 T36 T37 T38 T39 T40 T41 T42 T43 T44 T45)
  add_test(NAME ${id} COMMAND pruebas.bin $<TARGET_FILE:vision.bin> ${id})
  set_tests_properties(${id} PROPERTIES TIMEOUT 180 SKIP_RETURN_CODE 77)
endforeach()
