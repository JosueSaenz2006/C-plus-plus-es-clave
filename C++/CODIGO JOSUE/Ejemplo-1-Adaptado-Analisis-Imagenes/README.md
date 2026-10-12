# Ejemplo 1 adaptado: análisis de imágenes con OpenCV

> Volver a [CODIGO JOSUE](../INFO.md) · [README del repositorio](../../../README.md)
>
> **Procedencia:** versión propia, escrita con asistencia de IA, a partir del
> [Ejemplo 1 del docente](../../CODIGO%20VLADIMIR/Ejemplo-1-Carga-Análisis-Imágenes-OpenCV/Principal.cpp).
> El original **no se modifica**: sigue intacto en `CODIGO VLADIMIR`.

## Qué hace

Mide el **ancho, alto y número de canales** de una imagen suelta o de todas las imágenes de un directorio, y guarda el resultado en un CSV. Es la lectura y representación digital de imágenes de la Unidad 1 ([`cv::Mat`: filas × columnas × canales](../../../Conceptos/2.-OpenCV.md)). No hace reconocimiento de objetos ni usa redes neuronales.

## Diferencias respecto al ejemplo del docente

| Aspecto | Ejemplo del docente | Esta versión |
|---|---|---|
| `imread` + `resize` | `resize` se llama sin comprobar si `imread` falló | Se valida `imagen.empty()` antes de `resize` y se avisa con un error claro |
| Imágenes corruptas | Se avisa, pero igual se agregan al CSV con ancho y alto 0 | Se **omiten** y se cuentan en el resumen |
| Archivos que no son imagen | Se intenta leerlos todos | Se filtra por extensión (`jpg`, `png`, `bmp`, `tif`, `webp`, `pgm`, …) |
| Directorio inexistente o sin permiso | `directory_iterator` lanza una excepción y el programa termina | Mensaje de error y código de salida 1; se usan las variantes con `std::error_code`, sin excepciones |
| Ruta del dataset | Fija en el código (`./animal dataset/val/cats/`) | Argumento `--dir` (por defecto, el mismo dataset del docente, sin copiarlo) |
| CSV | Sin cabecera, ruta siempre fija (`data.csv`) | Con cabecera `ancho;alto;canales;ruta`, ruta configurable con `--csv`, y campos entrecomillados si la ruta contiene `;` o comillas |
| Orden de las filas | El que devuelva el sistema de archivos | Ordenado por ruta: el CSV es reproducible |
| Ventana (`imshow`, `waitKey`) | Siempre se abre y bloquea hasta pulsar una tecla | Solo con `--mostrar` |
| Memoria | Incluye `new int[3]` / `delete[]` a propósito, para practicar punteros | Todo con RAII (`cv::Mat`, `std::vector`, `std::ofstream`): no hay `new` ni `delete` |
| Punteros, arreglos y `stringstream` de práctica | Sí | No: son demostraciones didácticas del docente, aquí no aportan al análisis |
| Código de salida | Siempre 0 | 0 correcto, 1 error de uso o lectura, 2 error al escribir el CSV |

El CSV generado con las opciones por defecto contiene **las mismas 100 filas** que el `data.csv` del docente (verificado comparando ancho, alto, canales y nombre de archivo).

## Compilar

Desde esta carpeta. El `Makefile` detecta OpenCV con `pkg-config` (`opencv4`, `opencv5` u `opencv`) y funciona igual en Bash, Zsh y Fish:

```bash
make                         # genera analisis.bin
make OPENCV_PKG=opencv5      # fuerza el paquete si hay varios instalados
make clean
```

Sin `make`, a mano:

```bash
# Bash / Zsh
g++ -std=c++17 -O2 Principal.cpp $(pkg-config --cflags --libs opencv5) -o analisis.bin
```

```fish
# Fish: hay que partir la salida de pkg-config por espacios (si no, g++ recibe un solo argumento enorme)
g++ -std=c++17 -O2 Principal.cpp (pkg-config --cflags --libs opencv5 | string split -n " ") -o analisis.bin
```

## Ejecutar

Siempre **desde esta carpeta**, porque las rutas por defecto son relativas a ella:

```bash
./analisis.bin                                   # analiza el dataset de gatos y escribe salida/imagenes.csv
./analisis.bin --dir "/ruta/a/otras/imagenes"    # otro directorio
./analisis.bin --dir fotos --recursivo           # con subdirectorios
./analisis.bin --csv resultados/gatos.csv        # CSV en otra ruta (crea las carpetas)
./analisis.bin --imagen foto.jpg                 # solo una imagen: ancho, alto, canales y resize
./analisis.bin --imagen foto.jpg --mostrar       # la muestra en una ventana (necesita entorno gráfico)
./analisis.bin --original                        # respeta los canales reales del archivo
./analisis.bin --ayuda
```

`--original` usa `IMREAD_UNCHANGED`. Sin esa opción, `imread` convierte todo a 3 canales, igual que el ejemplo del docente: una imagen en grises aparecería con 3 canales. En el dataset de gatos las 100 imágenes tienen 3 canales con y sin la opción.

El CSV se escribe en `salida/`, que está en el `.gitignore`.

## Pruebas realizadas

Hechas en CachyOS con GCC 16.2 y OpenCV 5.0.0, compilando con `-Wall -Wextra -Wpedantic` (sin avisos):

| Caso | Resultado |
|---|---|
| Dataset de gatos por defecto | 100 imágenes leídas, 0 omitidas, CSV idéntico al del docente |
| Directorio inexistente | Error claro, salida 1 |
| La ruta es un archivo, no un directorio | Error claro, salida 1 |
| Directorio sin permiso de lectura | Error claro, salida 1 |
| Directorio vacío | CSV solo con cabecera, salida 0 |
| JPEG truncado + `.png` falso + `.txt` + imagen válida | 1 leída, 2 omitidas por ilegibles, 1 ignorada |
| Nombre de archivo con `;` y comillas (modo recursivo) | Campo entrecomillado correctamente en el CSV |
| CSV en ruta no escribible | Error, salida 2 |
| `--imagen` válida (`San-Basilio.jpg`) | 1243×1177×3 → 870×824 tras `resize` x0.7 |
| `--imagen` inexistente, corrupta o falsa | Error, no se llama a `resize`, salida 1 |
| `--escala abc`, opción desconocida, falta de valor | Error de uso, salida 1 |
| AddressSanitizer + UBSan (con detección de fugas) en 4 casos | Sin errores ni fugas |

**No validado:** el aspecto visual de `--mostrar`. Se ejecutó con Qt en modo `offscreen` durante 6 s y no lanzó excepciones, pero eso no comprueba que la ventana se vea bien. Pruébalo en tu escritorio.
