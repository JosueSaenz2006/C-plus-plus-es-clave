# Ejecutable aparte para grabar demostraciones: vision_demo.bin, en DEMOSTRACION/build (no toca build/vision.bin).
# Solo Principal.cpp es una copia (cambia la presentación de las ventanas); el núcleo se compila desde la carpeta
# del proyecto, sin copiarlo.
#   cmake -S DEMOSTRACION -B DEMOSTRACION/build && cmake --build DEMOSTRACION/build -j8
cmake_minimum_required(VERSION 3.16)
project(vision_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# El mismo OpenCV que ../CMakeLists.txt: 4.14 del tutorial del docente si existe; si no, el del sistema.
set(OPENCV_414_DIR "$ENV{HOME}/vision-computador/librerias/opencv-4.14.0-cuda/lib/cmake/opencv4")
if(NOT OpenCV_DIR AND EXISTS "${OPENCV_414_DIR}/OpenCVConfig.cmake")
  set(OpenCV_DIR "${OPENCV_414_DIR}")
endif()
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui videoio OPTIONAL_COMPONENTS viz)
message(STATUS "OpenCV version:  ${OpenCV_VERSION}")

set(PROYECTO ${CMAKE_CURRENT_SOURCE_DIR}/..)
add_executable(vision_demo.bin Principal.cpp ${PROYECTO}/Utilidades.cpp ${PROYECTO}/EcoBoceto.cpp
               ${PROYECTO}/Rendimiento.cpp ${PROYECTO}/Vista3D.cpp)
target_include_directories(vision_demo.bin PRIVATE ${OpenCV_INCLUDE_DIRS} ${PROYECTO})
target_link_libraries(vision_demo.bin PRIVATE ${OpenCV_LIBS})
target_compile_options(vision_demo.bin PRIVATE -Wall -Wextra)
if(OpenCV_viz_FOUND)
  target_compile_definitions(vision_demo.bin PRIVATE CON_VISTA_3D)
endif()
