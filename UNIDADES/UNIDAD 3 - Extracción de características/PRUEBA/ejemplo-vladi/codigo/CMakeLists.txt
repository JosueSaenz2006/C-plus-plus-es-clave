cmake_minimum_required(VERSION 3.16)
project(vision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui)

message(STATUS "OpenCV version:  ${OpenCV_VERSION}")
message(STATUS "OpenCV include:  ${OpenCV_INCLUDE_DIRS}")

add_executable(vision.bin Principal.cpp)
target_include_directories(vision.bin PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(vision.bin PRIVATE ${OpenCV_LIBS})

# Autoprueba con imágenes sintéticas (no forma parte de la entrega)
add_executable(prueba.bin prueba.cpp)
target_include_directories(prueba.bin PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(prueba.bin PRIVATE ${OpenCV_LIBS})
