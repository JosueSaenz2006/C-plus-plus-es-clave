cmake_minimum_required(VERSION 3.16)
project(practica2_vision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Localización automática de OpenCV (en CachyOS/Arch: /usr/lib/cmake/opencv5 o opencv4)
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui videoio)

message(STATUS "OpenCV encontrada: ${OpenCV_VERSION}")
message(STATUS "OpenCV includes:   ${OpenCV_INCLUDE_DIRS}")
message(STATUS "OpenCV librerías:  ${OpenCV_LIBS}")

# Directorio de recursos por defecto
add_definitions(-DRECURSOS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/recursos")

# Ejecutable principal interactivo y suite de pruebas
add_executable(vision.bin Principal.cpp Procesamiento.cpp)
add_executable(pruebas.bin tests/Pruebas.cpp Procesamiento.cpp)

foreach(objetivo vision.bin pruebas.bin)
  target_include_directories(${objetivo} PRIVATE ${OpenCV_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(${objetivo} PRIVATE ${OpenCV_LIBS})
  target_compile_options(${objetivo} PRIVATE -Wall -Wextra -O3)
endforeach()

# Habilitar suite CTest
enable_testing()
foreach(id
  T01_BETA_CERO
  T02_BETA_UNO
  T03_BETA_MEDIO
  T04_ALFA_CERO
  T05_ALFA_UNO
  T06_ALFA_MEDIO
  T07_MASCARA_BETA
  T08_RANGO_PIXELES
  T09_EXCEPCIONES
  T10_LIENZO_DOCENTE
)
  add_test(NAME ${id} COMMAND pruebas.bin ${id})
  set_tests_properties(${id} PROPERTIES TIMEOUT 30)
endforeach()
