cmake_minimum_required(VERSION 3.16)
project(practica2_vision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui videoio)

add_compile_definitions(RECURSOS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/recursos")
add_compile_options(-Wall -Wextra)
add_executable(vision.bin Principal.cpp Procesamiento.cpp)
add_executable(pruebas.bin tests/Pruebas.cpp Procesamiento.cpp)
target_link_libraries(vision.bin PRIVATE ${OpenCV_LIBS})
target_link_libraries(pruebas.bin PRIVATE ${OpenCV_LIBS})

enable_testing()
foreach(id T01_BETA_CERO T02_BETA_UNO T03_BETA_MEDIO T04_ALFA_CERO T05_ALFA_UNO
           T06_ALFA_MEDIO T07_MASCARA_BETA T08_RANGO_PIXELES T09_EXCEPCIONES T10_LIENZO_DOCENTE T11_SEGMENTACION_HSV)
  add_test(NAME ${id} COMMAND pruebas.bin ${id})
  set_tests_properties(${id} PROPERTIES TIMEOUT 30)
endforeach()
