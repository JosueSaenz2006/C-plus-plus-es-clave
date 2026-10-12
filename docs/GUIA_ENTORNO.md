# Guía del entorno: clonar, compilar, ejecutar y documentar

> Volver al [README](../README.md) · Contexto: [CONTEXTO_ACADEMICO.md](CONTEXTO_ACADEMICO.md)

Probado en **CachyOS (Arch Linux)** con GCC 16.2, GNU Make 4.4, CMake 4.4, pkg-config 3.0 y OpenCV 5.0.0. Fish 4.9 está instalado; los comandos se muestran para Bash/Zsh y para Fish cuando difieren.

## 1. Clonar

```bash
git clone https://github.com/JosueSaenz2006/C-plus-plus-es-clave.git
cd C-plus-plus-es-clave
```

El repositorio incluye el dataset de animales (unos 20 MB), así que el clon tarda un poco.

## 2. Preparar el entorno

Comprobar qué hay instalado:

```bash
g++ --version
make --version
pkg-config --list-all | grep -i opencv     # en Fish también funciona igual
```

Instalar lo necesario (solo si falta algo):

```bash
sudo pacman -S --needed base-devel opencv
```

`base-devel` trae `g++`, `make` y `pkgconf`. **No** hace falta CUDA, cuDNN, OpenCL ni VTK para los ejemplos de este repositorio.

### Nombre del paquete de OpenCV

`pkg-config` llama al paquete distinto según la versión:

| Versión instalada | Nombre en `pkg-config` |
|---|---|
| OpenCV 4.x (Ubuntu/Debian: `libopencv-dev`) | `opencv4` |
| OpenCV 5.x (CachyOS/Arch hoy) | `opencv5` |

Los `Makefile` de los ejemplos con OpenCV prueban `opencv4`, `opencv5` y `opencv`, en ese orden, y usan el primero que exista. Si hay varios instalados y quieres otro:

```bash
make OPENCV_PKG=opencv5
```

Esa forma funciona igual en Bash, Zsh y Fish.

## 3. Compilar y ejecutar cada proyecto

Siempre **desde la carpeta del proyecto**. Las rutas tienen espacios y tildes: van entre comillas.

| Proyecto | Carpeta | Comandos |
|---|---|---|
| Ejemplo 0 (Fibonacci) | `C++/CODIGO VLADIMIR/Ejemplo-0-Estructura-Básica-Proyecto-C++` | `make` y `make run` |
| Ejemplo 1 (docente) | `C++/CODIGO VLADIMIR/Ejemplo-1-Carga-Análisis-Imágenes-OpenCV` | `make` y `make run` |
| Ejemplo 1 adaptado | `C++/CODIGO JOSUE/Ejemplo-1-Adaptado-Analisis-Imagenes` | `make` y `./analisis.bin --ayuda` |
| CodigoPiramide | `C++/CODIGO JOSUE/C-plus-plus-es-clave/CodigoPiramide` | `make` y `make run` |

Ejemplo completo, igual en Bash, Zsh y Fish:

```bash
cd "C++/CODIGO VLADIMIR/Ejemplo-0-Estructura-Básica-Proyecto-C++"
make
make run
```

Notas:

- **Ejemplo 1 (docente):** `make run` abre una ventana y se queda **esperando una tecla** (`waitKey(0)`). Después escribe `data.csv`, lo que modifica ese archivo del repositorio; puedes descartarlo con `git checkout -- data.csv`.
- **Ejemplo 1 adaptado:** no abre ventanas salvo con `--mostrar`, y escribe en `salida/`, que está ignorada por git. Opciones en su [README](../C++/CODIGO%20JOSUE/Ejemplo-1-Adaptado-Analisis-Imagenes/README.md).
- El `Makefile` original del docente para el Ejemplo 1 está en `Makefile.profesor` (usa rutas de su equipo y no funciona en otras máquinas).

### Compilar a mano sin `make`

La diferencia entre shells está en la **sustitución de comandos**: Bash/Zsh parten la salida de `$(...)` por espacios, y Fish solo por saltos de línea.

```bash
# Bash / Zsh
g++ -std=c++17 Principal.cpp $(pkg-config --cflags --libs opencv5) -o vision.bin
```

```fish
# Fish: la sustitución de comandos solo separa por saltos de línea, no por espacios,
# así que hay que partir la salida de pkg-config a mano
g++ -std=c++17 Principal.cpp (pkg-config --cflags --libs opencv5 | string split -n " ") -o vision.bin

# alternativa: guardar las banderas en una lista
pkg-config --cflags --libs opencv5 | read -a flags
g++ -std=c++17 Principal.cpp $flags -o vision.bin
```

Con `(pkg-config …)` o `$(pkg-config …)` a secas, Fish pasa todas las banderas como **un único argumento** y `g++` falla con `Nombre de fichero demasiado largo`. Por eso `make` es la opción más cómoda.

Variables de entorno de un solo comando:

```bash
# Bash / Zsh
OPENCV_PKG=opencv5 make
```

```fish
# Fish
env OPENCV_PKG=opencv5 make
```

## 4. Errores frecuentes

| Síntoma | Causa probable | Solución |
|---|---|---|
| `No se encontro OpenCV con pkg-config` | OpenCV no instalado | `sudo pacman -S opencv` |
| `pkg-config no conoce el paquete 'opencv4'` | El sistema tiene `opencv5` (o al revés) | `make OPENCV_PKG=opencv5`; lista: `pkg-config --list-all \| grep -i opencv` |
| `opencv2/...: No such file or directory` | Falta `-I` de OpenCV al compilar a mano | Usar `pkg-config --cflags` o el `Makefile` |
| `undefined reference to cv::...` | Falta enlazar OpenCV | Añadir `pkg-config --libs opencv5` al comando |
| `*** missing separator` en un Makefile | Los comandos de una receta deben empezar con un **tabulador**, no espacios | Reemplazar los espacios iniciales por un tab |
| `make: *** No hay nada para construir` / `No rule to make target` | Se ejecutó `make` fuera de la carpeta del proyecto | `cd` a la carpeta del `Makefile` |
| `cd: no such file or directory` con rutas largas | Falta entrecomillar rutas con espacios o tildes | `cd "C++/CODIGO VLADIMIR/…"` |
| El programa dice que no encuentra la imagen o el directorio | Se ejecutó desde otra carpeta; las rutas son relativas | Ejecutar desde la carpeta del ejemplo |
| `Vacío/No pudo leer: …` o crash en `resize` (ejemplo del docente) | `imread` devolvió una imagen vacía (ruta incorrecta o archivo corrupto) | Revisar la ruta; la versión adaptada lo valida |
| La ventana se abre y se cierra al instante | Falta `waitKey(0)` | Añadir `waitKey(0)` tras `imshow` |
| Colores intercambiados al usar otra librería | OpenCV guarda **BGR**, no RGB | Convertir con `cvtColor(…, COLOR_BGR2RGB)` |
| `./vision.bin: no se encontró la orden` | Falta `./` o no se compiló | `make` y luego `./vision.bin` |
| Cambios en `vision.bin` o `.o` no aparecen en `git status` | Están en el `.gitignore` a propósito | Es lo esperado |

## 5. Añadir un ejercicio nuevo

1. Elegir dónde va: ejercicios propios en `C++/CODIGO JOSUE/`; **nunca** dentro de `CODIGO VLADIMIR`.
2. Crear una carpeta con nombre descriptivo y copiar la estructura de un ejercicio anterior: `Principal.cpp`, `Utilidades.hpp`, `Utilidades.cpp` y `Makefile` (ver [info.md](../C++/info.md)).
3. Cambiar el método en el `.hpp` y el `.cpp`, y la llamada en `Principal.cpp`. Los valores por defecto de los parámetros van solo en el `.hpp`.
4. Si usa OpenCV, copiar el `Makefile` del [Ejemplo 1 adaptado](../C++/CODIGO%20JOSUE/Ejemplo-1-Adaptado-Analisis-Imagenes/Makefile).
5. Compilar con `make` y ejecutar con `make run`.
6. Escribir un `.md` en la carpeta del ejercicio con la lógica, el comando y la salida **real**.
7. Añadir una fila en [CODIGO JOSUE/INFO.md](../C++/CODIGO%20JOSUE/INFO.md) y, si aplica, en el README.
8. Antes de hacer commit: `git status`. Los binarios y `salida/` no deben aparecer.

## 6. Documentar experimentos

Plantilla para cada experimento (copiar en el `.md` del ejercicio y rellenar **solo con lo observado**):

```markdown
## Experimento: <nombre corto>

- **Fecha:**
- **Objetivo / pregunta:**
- **Entorno:** SO, compilador, versión de OpenCV
- **Comando(s) ejecutados:**
- **Resultado observado:** (salida real, copiada del terminal)
- **Conclusión:**
- **Pendiente / limitaciones:**
```

Si algo no se pudo probar (por ejemplo, ver una ventana), se escribe tal cual en "limitaciones".

## 7. Aceleración por GPU (trabajo posterior)

El tutorial del docente describe cómo compilar OpenCV con CUDA, OpenCL y VTK. **No se ha hecho todavía.** Estado detectado en este equipo:

| Componente | Estado |
|---|---|
| GPU | NVIDIA GeForce RTX 3060 Laptop (capacidad de cómputo 8.6), controlador 615.78.08 |
| CUDA (`nvcc`) | Instalado (paquete `cuda` 13.4.2) |
| cuDNN | **No instalado** |
| OpenCL | Plataforma "NVIDIA CUDA" visible con `clinfo`; `opencl-headers` no instalado |
| VTK | Instalado (9.7.1) |
| OpenCV de pacman (5.0.0) | GUI Qt6, OpenCL y VTK activados, **sin CUDA** |

Para usar CUDA con OpenCV hay que compilarlo desde el código fuente siguiendo el tutorial del docente. Eso instala dependencias pesadas y tarda mucho, por lo que se deja para cuando se vea en clase.
