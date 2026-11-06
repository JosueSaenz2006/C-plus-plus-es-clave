cmake_minimum_required(VERSION 3.16)
project(vision LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Igual que los CMakeLists del docente, pero sin fijar CMAKE_PREFIX_PATH a /home/vlarobbyk/...:
# find_package encuentra el OpenCV 4 o 5 instalado en el sistema (en CachyOS: /usr/lib/cmake/opencv5).
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui videoio)

message(STATUS "OpenCV version:  ${OpenCV_VERSION}")
message(STATUS "OpenCV include:  ${OpenCV_INCLUDE_DIRS}")
message(STATUS "OpenCV libs:     ${OpenCV_LIBS}")

# Aplicación (mismo nombre de ejecutable que en los ejemplos de clase) y pruebas automáticas
add_executable(vision.bin Principal.cpp Utilidades.cpp)
add_executable(pruebas.bin tests/Pruebas.cpp Utilidades.cpp)

foreach(objetivo vision.bin pruebas.bin)
  target_include_directories(${objetivo} PRIVATE ${OpenCV_INCLUDE_DIRS} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(${objetivo} PRIVATE ${OpenCV_LIBS})
  target_compile_options(${objetivo} PRIVATE -Wall -Wextra)
endforeach()

# Cada prueba es un proceso aparte: ctest las puede correr en paralelo (ctest -j).
# Código 77 = prueba omitida (por ejemplo, si no hay códec para escribir vídeo).
enable_testing()
foreach(id T01 T02 T03 T04 T05 T06 T07 T08 T09 T10 T11 T12 T13 T14 T15 T16)
  add_test(NAME ${id} COMMAND pruebas.bin $<TARGET_FILE:vision.bin> ${id})
  set_tests_properties(${id} PROPERTIES TIMEOUT 180 SKIP_RETURN_CODE 77)
endforeach()
