# Pruebas y resultados

> Volver al [README](../README.md) · Fundamento: [FUNDAMENTO_TECNICO.md](FUNDAMENTO_TECNICO.md) · Correspondencia: [CORRESPONDENCIA_CLASE.md](CORRESPONDENCIA_CLASE.md)

Todos los resultados de este documento salen de comandos ejecutados el 5 de noviembre de 2026 en el equipo descrito abajo. La última ejecución completa (16 pruebas) se hizo después de añadir Borroso, Difuminado, los bordes de Canny y el relleno vertical, compilando desde cero en una carpeta nueva. Los registros completos están en [`resultados/`](../resultados/).

## 1. Entorno

| Componente | Versión / estado |
|---|---|
| Sistema | CachyOS (Arch Linux), kernel 7.2.9-2-cachyos, x86_64; KDE Plasma sobre Wayland, pantalla 1920×1080 |
| Compilador | GCC 16.2.1 (`g++`), C++17 |
| Construcción | CMake 4.4.4, GNU Make 4.4.1 |
| OpenCV | 5.0.0 (paquete `opencv` de pacman), encontrado por CMake en `/usr/lib/cmake/opencv5`; GUI Qt6 6.12, vídeo FFMPEG + GStreamer + V4L2, paralelismo TBB |
| Webcam | Cámara integrada del portátil (`Integrated Camera`, `/dev/video0`), conectada a mitad del trabajo. Las pruebas automáticas no la usan |
| Herramienta opcional | `ffmpeg`, solo para unir los vídeos de la demostración lado a lado |

## 2. Comandos ejecutados

```bash
rm -rf build
cmake -S . -B build              # OpenCV 5.0.0 encontrado sin rutas fijas
cmake --build build -j8          # 0 advertencias con -Wall -Wextra (resultados/compilacion.txt)
cd build
ctest -j4                        # 16/16 (resultados/ctest.txt)
./pruebas.bin ./vision.bin       # tabla completa (resultados/salida_pruebas.txt y reporte_pruebas.md)
```

La ejecución final se hizo en una carpeta de compilación nueva fuera del proyecto (equivalente a borrar `build`), para no interrumpir el programa que estaba abierto con la webcam.

## 3. Resultados de las pruebas automáticas

Las pruebas generan sus propios fotogramas con `cv::Mat`: un fondo uniforme con ruido gaussiano (σ = 4) y un rectángulo de 40×80 que avanza 8 px por fotograma; y, para la demostración, un fondo con textura y una persona esquemática que esquiva proyectiles (ruido σ = 2). Las semillas son fijas: los números se repiten en cada ejecución, salvo los tiempos.

| ID | Caso | Esperado | Observado | Resultado |
|---|---|---|---|---|
| T01 | Procesa una imagen válida sin excepciones | Sin excepciones; salida 320×240 `CV_8UC3` | Sin excepciones; salida 320×240 `CV_8UC3` | **PASA** |
| T02 | La segmentación identifica una región conocida | IoU mínimo ≥ 0,90 (rectángulo, 30 fotogramas) y ≥ 0,85 (persona, 120 fotogramas) | IoU mínimo rectángulo = 0,958; persona = 0,923 (media 0,944) | **PASA** |
| T03 | No detecta movimiento si la escena no cambia | 0 píxeles de sujeto y 0 estelas en 30 fotogramas | 0 píxeles de sujeto; 0 estelas; 0 píxeles de cambio; error del fondo calibrado = 0,02 niveles | **PASA** |
| T04 | El historial nunca supera el máximo | Máximo 5; al final 5; distancia entre estelas = separación | Separación 1: máx. 5, final 5, distancias [1,1,1,1]; separación 3: máx. 5, final 5, distancias [3,3,3,3] | **PASA** |
| T05 | La transparencia baja con la antigüedad | α decreciente en (0; 0,80]; α medido en la imagen = teórico ± 0,05 | Edad 0: 0,80; edad 6: 0,60 (medido 0,60); edad 12: 0,40 (medido 0,40); edad 18: 0,20 (medido 0,20) | **PASA** |
| T06 | El fondo conserva sus píxeles | Diferencia máxima 0 fuera de las siluetas y de su contorno difuminado | 0 niveles en 55 829 píxeles de fondo. Contraejemplo: mezclar fotogramas completos da 0,61 niveles de diferencia media | **PASA** |
| T07 | El sujeto actual queda visible y opaco | Diferencia 0 dentro del sujeto aunque haya estelas debajo | 0 niveles en 2516 píxeles; 5151 píxeles de estelas debajo | **PASA** |
| T08 | Parámetros extremos sin accesos inválidos | 36 combinaciones × 12 fotogramas (Borroso, Difuminado y Canny incluidos, de −999 a 999, y el relleno activado) y 7 entradas raras sin excepciones | 0 comprobaciones fallidas; 7/7 entradas raras correctas (vacía, gris, flotante, 1×1, 2×3, cambios de resolución) | **PASA** |
| T09 | Sin cámara: error controlado | Código 1 y "No se pudo abrir la cámara 99" | Código 1; `ERROR: No se pudo abrir la cámara 99` | **PASA** |
| T10 | Archivo inexistente: error controlado | Código 1 y "el archivo de vídeo no existe" | Código 1; `ERROR: el archivo de vídeo no existe: …/no_existe.mp4` | **PASA** |
| T11 | El final del vídeo termina sin bloquearse | Código 0 y 170 fotogramas antes de 120 s | Código 0; 170 fotogramas; 0,70 s | **PASA** |
| T12 | Vídeo exportado correcto | 170 fotogramas de 640×360; diferencia con el procesamiento en memoria ≤ 3; fondo lejano ≤ 3; ≥ 3 estelas visibles en t = 100 | 170 fotogramas (+0 sobrantes); 640×360; diferencia media 1,20; fondo lejano máx. 1,05; 5 estelas visibles | **PASA** |
| T13 | Sin recursos externos ocultos | Carpeta vacía al inicio; al final solo los 2 vídeos generados | Vacía al inicio; código 0; `demo_entrada.avi` (2197 KiB) y `demo_estelas.avi` (2288 KiB), creados durante la prueba | **PASA** |
| T14 | `absdiff` consecutivo no da el cuerpo completo | IoU medio: resta con el fondo ≥ 0,90; `absdiff` consecutivo < 0,50 | 0,964 frente a 0,167 | **PASA** |
| T15 | Borroso y Difuminado | Borde duro ≤ 2 columnas de transición y Difuminado 10 ≥ 6; sin halo oscuro (R ≥ 147); Borroso 8 baja el ruido dentro de la estela a < 80 %; fondo lejano sin cambios | Borde duro 0 columnas y difuminado 7; R mínimo 149,5; ruido 2,81 → 1,84; fondo lejano 0 | **PASA** |
| T16 | Cara del color de la pared | Con cabello: sin ayudas la cara se pierde (< 50 %); con Canny (por defecto) o con relleno se recupera (≥ 95 %). Sin cabello: el relleno solo no basta (< 50 %) y Canny sí (≥ 80 %) | Con cabello: sin ayudas 0 %, Canny 100 % (IoU 0,976), relleno 100 %. Sin cabello: relleno 0 %, Canny 100 % | **PASA** |

**Resumen: 16 pasan, 0 fallan, 0 omitidas.** CTest: `100% tests passed out of 16`.

Notas sobre los criterios:

- **T05** se mide con Borroso y Difuminado en 0: comprueba solo la ley de transparencia.
- **T06** compara cada píxel de fondo de la salida con el de la entrada, fuera de las siluetas y de su contorno suave: cualquier duplicación o difuminado del fondo daría una diferencia mayor que 0. El contraejemplo muestra que la prueba distingue los dos métodos.
- **T09** usa la cámara 99 para no depender de si el equipo tiene webcam. Antes de conectar la webcam, `./vision.bin --sin-ventanas` (cámara 0) respondió `ERROR: No se pudo abrir la cámara 0`, código 1.
- **T12** vuelve a procesar el vídeo de entrada dentro de la prueba y lo compara con lo que exportó la aplicación; la diferencia de 1,20 niveles es la pérdida del códec MJPG.
- **T13** se complementó ejecutando `ctest` sin red (abajo).
- **T02 y T14** dan algo menos que antes de añadir Canny (rectángulo 0,995 → 0,958): Canny suma ~1 px de borde alrededor del sujeto.
- **T16** reproduce la cara del usuario con la webcam: una cara que difiere solo 25 niveles del fondo (umbral 35), con ojos y boca oscuros, sobre un suéter oscuro, con y sin cabello encima.
- **T15** usa estelas separadas 80 px y mide el perfil del canal R a través del contorno, promediando 40 filas para quitar el ruido. El sujeto es más rojo que el fondo: si el negro de fuera de la silueta se mezclara, el contorno bajaría del valor del fondo.

## 4. Verificaciones adicionales

| Verificación | Comando | Resultado |
|---|---|---|
| Accesos inválidos a memoria y comportamiento indefinido | Compilación aparte con `-fsanitize=address,undefined` y `ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./pruebas.bin ./vision.bin` | 16/16 sin ningún informe de los sanitizadores (la `vision.bin` de T09–T13 también estaba instrumentada) |
| Sin red | `unshare -rn ctest -j4` | 16/16 |
| Ventanas y trackbars (`namedWindow`, `createTrackbar`, `getTrackbarPos`, `imshow`, `waitKey`) | `QT_QPA_PLATFORM=offscreen ./vision.bin demo_entrada.avi --salida gui_salida.avi` | Código 0; 170 fotogramas; el vídeo es idéntico (diferencia máxima 0) al de `--sin-ventanas` |
| Ventanas y trackbars bajo los sanitizadores | La misma orden con la `vision.bin` compilada con `-fsanitize=address,undefined` | Código 0; 170 fotogramas; ningún informe |
| Exportación `.mp4` | `./vision.bin demo_entrada.avi --sin-ventanas --salida salida.mp4` + `ffprobe` | mpeg4, 640×360, 170 fotogramas |
| Errores de línea de comandos | `--inventada`, `--salida` sin nombre, `--salida /directorio/inexistente/x.avi` | Código 1 con mensaje en los tres casos |
| Fragilidad del Ejemplo 7 | `getStructuringElement(MORPH_CROSS, Size(0,0))` en un programa aparte | `cv::Exception`: `anchor.inside(Rect(0, 0, ksize.width, ksize.height))`. Este proyecto limita el kernel a impar ≥ 1 |

## 5. Webcam real

Durante estas pruebas no se miró ni se conservó ninguna imagen de la cámara; solo se midieron números. El efecto con una persona real lo vio el usuario en su pantalla.

| Verificación | Comando | Resultado |
|---|---|---|
| Detección | `v4l2-ctl --list-devices` y `--list-formats-ext` | `Integrated Camera` en `/dev/video0` (`/dev/video1` es de metadatos); MJPG 1280×720 y 640×480 a 30 fps; YUYV 640×480 a 30 fps |
| Apertura con OpenCV | Programa de diagnóstico que lee 90 fotogramas | Backend GStreamer; 640×480; 30,2 fps medidos; brillo medio 57,8 en los 10 primeros fotogramas y 112,5 en los 10 últimos (la exposición automática tarda unos 3 s en ajustarse); contraste 70,2 (imagen real, sin tapa de privacidad) |
| Programa sin ventanas, cortado con Ctrl+C | `timeout --preserve-status -s INT 8 ./vision.bin 0 --sin-ventanas --salida prueba.avi` | Código 0; fondo calibrado en el fotograma 120 (3 s de espera + 30 de promedio); 230 fotogramas en 8 s; el AVI exportado se abre (640×480, 230 fotogramas). Se borró sin abrirlo |
| Programa con ventanas | `./vision.bin 0` en el escritorio | Primera versión: la imagen no se veía (defecto 3). Con el arreglo: una sesión de 17 796 fotogramas (unos 10 minutos a 30 fps) terminó normalmente (código 0). La versión con Borroso y Difuminado: sesión de 17 040 fotogramas (unos 9,5 minutos); la tecla `f` recapturó el fondo, que quedó listo 120 fotogramas después (3 s de espera + 30 de promedio), y terminó normalmente (código 0) |
| Cara del usuario | Capturas de pantalla del usuario (Umbral 56 y 91) | La máscara tenía un hueco donde estaba la cara (piel parecida a la pared crema) y las estelas se pintaban sobre ella. Se reprodujo en T16 y se añadieron los bordes de Canny (activados por defecto) y el relleno vertical (opcional) |

## 6. Defectos encontrados durante el desarrollo

1. **Compilación: `contourArea` no declarada.** En OpenCV 5 esa función pasó del módulo `imgproc` al nuevo módulo `geometry`, que OpenCV 4 no tiene (lo mismo ocurre con `boundingRect`). Se usa `connectedComponentsWithStats`, que está en `imgproc` en ambas versiones, para el área y el recuadro de cada región.
2. **Primera ejecución de CTest: T02 falló** (IoU mínimo 0,042 = 3200 / 76 800: en algún fotograma la máscara cubría toda la imagen). Diagnóstico: el **fotograma sintético de entrada** llegaba con el canal R entero en 0 o en 255. La causa estaba en el generador de ruido de las pruebas, que llamaba `rng.fill(ruido, RNG::NORMAL, 0, sigma)` con escalares sueltos: en este OpenCV 5.0.0 eso dejó valores basura en el tercer canal en 31 de 60 fotogramas de un programa de diagnóstico; con `Scalar::all(0), Scalar::all(sigma)` hubo 0 de 60. El fallo dependía del estado de la memoria, por eso cambiaba según los hilos y la optimización, y con AddressSanitizer no aparecía. El código de la aplicación no tenía el defecto (no pasa escalares sueltos a parámetros `InputArray`). Corrección: `Scalar::all(...)` más una verificación con `meanStdDev` que detiene la prueba si el ruido generado no tiene media ≈ 0 y desviación ≈ σ.
3. **Ventanas en Wayland: la imagen no se veía.** En la captura del usuario, `Composicion` mostraba solo los trackbars y `Depuracion` un lienzo diminuto. Medido con `getWindowImageRect` en un programa de prueba (imagen de 640×480 y 6 trackbars):

   | Plataforma de Qt | Modo de ventana | Imagen mostrada |
   |---|---|---|
   | Wayland | `WINDOW_AUTOSIZE` | 1×1 |
   | Wayland | `WINDOW_NORMAL` + `resizeWindow` | 36×27 |
   | XWayland (xcb) | `WINDOW_AUTOSIZE` | 640×480 |
   | XWayland (xcb) | `WINDOW_NORMAL` + `resizeWindow` | 276×207 |

   Corrección: `setenv("QT_QPA_PLATFORM", "xcb;wayland", 0)` antes de crear las ventanas (con la lista, Qt eligió xcb: 640×480; si no hubiera XWayland, usaría Wayland), y la composición se muestra a 960 px de ancho porque el usuario la pidió más grande.
4. **Compilación: `DIST_L2` no declarada.** En OpenCV 5 la constante pasó al módulo `geometry` aunque `distanceTransform` sigue en `imgproc`. Se usa su valor (2) con un nombre propio, `DISTANCIA_EUCLIDEA`, para no depender de un módulo que OpenCV 4 no tiene.
5. **El relleno vertical activado por defecto hizo fallar T02** (IoU de la persona 0,588): en la demostración, un proyectil pegado al torso se unió con los pies y el relleno llenó todo lo que había entre ambos. Como Canny solo ya recupera la cara en T16, el relleno quedó apagado por defecto y T02 volvió a 0,923.

## 7. Evidencias

| Archivo en `resultados/` | Contenido |
|---|---|
| `comparacion_esquiva_t100.png` | Original y composición en plena esquiva: estelas borrosas y difuminadas que se desvanecen, sujeto actual nítido, fondo intacto, proyectiles sin estela |
| `comparacion_desvanecimiento_t140.png` | La persona ya se detuvo: las estelas se apagan |
| `demo_comparacion.mp4` | Vídeo de la demostración lado a lado (H.264, 1280×360, 170 fotogramas) |
| `borde_duro_difuminado_borroso.png` | Prueba T15 ampliada: borde duro, Difuminado 10 y Borroso 8 |
| `cara_camuflada.png` | Prueba T16: con cabello, sin ayudas y con Canny; sin cabello, solo relleno y con Canny |
| `segmentacion_vs_absdiff_t15.png` | Verdad, resta con el fondo y `absdiff` consecutivo |
| `mascara_persona_t100.png` | Máscara de la persona: verde acierto, rojo falta, azul sobra (un proyectil sobre el cuerpo) |
| `alfa_por_edad.png` | Composición de T05 (α = 0,6 / 0,4 / 0,2) |
| `reporte_pruebas.md`, `salida_pruebas.txt`, `ctest.txt`, `compilacion.txt` | Salidas completas de la ejecución final |

El vídeo lado a lado se armó con `ffmpeg` a partir de los vídeos que genera T12:

```bash
ffmpeg -i build/pruebas_salida/T12/demo_entrada.avi -i build/pruebas_salida/T12/demo_estelas.avi \
       -filter_complex hstack -c:v libx264 -pix_fmt yuv420p -crf 23 resultados/demo_comparacion.mp4
```

## 8. Verificaciones que no se pudieron realizar

- **Calidad del efecto con una persona real.** No se miraron imágenes de la cámara; solo el usuario vio el resultado. Sombras, desenfoque de movimiento y cambios de luz con la webcam no se midieron con números.
- **Canny y relleno con la cara real.** Se midieron con la escena sintética de T16; falta que el usuario confirme con su cámara que la cara ya no queda como un hueco.
- **Teclas** `p` y `g`: no se comprobaron. La tecla `f` sí funcionó con la webcam (sección 5).
- **OpenCV 4.** No está instalado; el proyecto solo se compiló con OpenCV 5.0.0.
- **Resoluciones altas.** La webcam admite 1280×720, pero OpenCV la abrió a 640×480; no se probó el programa a 1280×720 o más.
