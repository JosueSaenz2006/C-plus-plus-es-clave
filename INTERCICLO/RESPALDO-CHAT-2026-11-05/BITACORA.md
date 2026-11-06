# Bitácora del proyecto interciclo: estelas temporales con OpenCV

Sesión de trabajo del 5 de noviembre de 2026 (CachyOS, GCC 16.2.1, CMake 4.4.4, OpenCV 5.0.0, webcam integrada del portátil).
Proyecto: `INTERCICLO/Proyecto-Interciclo-Estelas/`. Todo lo que aparece aquí se midió o se observó durante la sesión; lo que no se verificó lo dice expresamente.

## 1. Estado al cerrar la sesión

- 16 de 16 pruebas automáticas pasan (CTest), también bajo AddressSanitizer + UBSan y sin red.
- Valores iniciales de las barritas. En la ventana `Depuracion`: Umbral 35, Kernel 7, Canny 30 y Relleno 0. En la ventana `Composicion`: Estelas 6, Separacion 6, Intensidad 70, Borroso 5, Difuminado 10 y Efecto 1.
- **Pendiente: el problema de iluminación** (sección 4). Por decisión del usuario no se modificó nada después de detectarlo.

Cómo ejecutarlo:

```fish
cd ~/Escritorio/Escritorio/UNIVERSIDAD-VISION/UNIDAD1/EJEMPLOS-CODIGO/C-plus-plus-es-clave/INTERCICLO/Proyecto-Interciclo-Estelas
cmake -S . -B build && cmake --build build -j   # solo si cambió el código
./build/vision.bin                              # webcam (ESC/q salir, f fondo, p pausa, g captura)
cd build && ctest                               # pruebas
```

## 2. Cronología

1. **Auditoría de los ejemplos del docente.** Se leyeron los Ejemplos 0 a 7, `Unidad-1.pdf` y el tutorial de OpenCL.
   - No se encontraron `Vision_Parte2.pdf`, la carpeta `referencias_profesor/` ni los ZIP de los Ejemplos 2, 3 y 5.
   - Fragilidades comprobadas en los ejemplos: `video >> frame` sin comprobar si el fotograma está vacío, `imread` sin validar, salida silenciosa si la cámara no abre, rutas fijas `/home/vlarobbyk/...`.
   - En el Ejemplo 7, poner el trackbar Kernel en 0 lanza `cv::Exception` (comprobado).
2. **Primera versión.** Fondo por promedio de 30 fotogramas, resta con el fondo (mayor diferencia entre B, G y R), umbral, apertura y cierre, relleno de contornos, filtro por área, historial en `deque` con separación y vida útil, transparencia lineal por edad, composición sobre el fotograma actual con el sujeto actual encima, trackbars, teclas y exportación de vídeo.
3. **Pruebas T01–T14** con fotogramas sintéticos: rectángulo y persona esquemática que esquiva proyectiles.
4. **Webcam conectada.**
   - `Integrated Camera` en `/dev/video0`: MJPG 1280×720 y 640×480 a 30 fps.
   - OpenCV la abre por GStreamer a 640×480, con **30,2 fps medidos**.
   - **El brillo medio pasó de 57,8 a 112,5 en los primeros 3 s**: la exposición automática tarda en estabilizarse.
5. **Ventanas diminutas en Wayland** (captura 01). Se agrandó la vista de la composición a 960 px.
6. **Más borroso y difuminado** (pedido del usuario): barritas Borroso y Difuminado y prueba T15.
7. **La cara no se detectaba** (capturas 02 y 03): bordes de Canny, relleno vertical opcional y prueba T16.
8. **Iluminación** (captura 04): queda pendiente (sección 4).

## 3. Descubrimientos (para documentar)

| # | Descubrimiento | Evidencia | Qué se hizo |
|---|---|---|---|
| 1 | En OpenCV 5, `contourArea`, `boundingRect` y la constante `DIST_L2` pasaron de `imgproc` al módulo nuevo `geometry` (OpenCV 4 no lo tiene) | Errores de compilación | Área y recuadro con `connectedComponentsWithStats`; `DIST_L2` reemplazada por su valor (2) con un nombre propio |
| 2 | `rng.fill(m, RNG::NORMAL, 0, sigma)` con escalares sueltos dejó basura en el tercer canal en este OpenCV 5.0.0 | 31 de 60 fotogramas sintéticos con el canal R en 0 o 255; con `Scalar::all` 0 de 60 | `Scalar::all(...)` y una verificación del ruido en las pruebas (solo afectaba a las pruebas, no a la aplicación) |
| 3 | Con Qt en Wayland, `WINDOW_AUTOSIZE` mostraba la imagen en 1×1 | `getWindowImageRect`: Wayland 1×1; Wayland + `resizeWindow` 36×27; XWayland 640×480 | `setenv("QT_QPA_PLATFORM", "xcb;wayland", 0)` y vista de 960 px de ancho |
| 4 | La exposición automática tarda unos 3 s en estabilizarse | Brillo medio 57,8 → 112,5 | La calibración espera 3 s antes de promediar el fondo |
| 5 | El fondo calibrado con la persona dentro deja una "mancha" fija donde estaba | Observado por el usuario | Recapturar con `f` saliendo del encuadre; la tecla `f` funcionó (fondo listo 120 fotogramas después) |
| 6 | Un desenfoque simple de la silueta oscurece el contorno, porque fuera del cuerpo la silueta es negra | — | Desenfoque normalizado (silueta desenfocada ÷ máscara desenfocada) + `blendLinear`. T15: sin halo (R mínimo 149,5 con fondo 150); borroso 8 baja el ruido de 2,81 a 1,84 |
| 7 | La cara (piel clara) frente a la pared crema no supera el umbral; el hueco se abre por un costado y las estelas se pintan sobre la cara. Subir el Umbral (56, 91) lo empeora | Capturas 02 y 03 | Bordes nuevos con Canny (activado) y relleno vertical (opcional). T16: cara detectada 0 % → 100 % |
| 8 | El relleno vertical rellena de más con los brazos abiertos | En la demo, el IoU de la persona bajó de 0,923 a 0,588 | Relleno apagado por defecto |
| 9 | **Cambios de iluminación o exposición entre la calibración y el uso hacen que la pared entera parezca "sujeto"** | Captura 04 (sección 4) | **Pendiente** |

Sesiones reales con la webcam:
- 230 fotogramas en 8 s sin ventanas, con Ctrl+C limpio y el AVI exportado válido.
- 17 796 fotogramas (≈ 10 min) con ventanas.
- 17 040 fotogramas con Borroso y Difuminado.
- Todas terminaron con código 0.

## 4. Problema pendiente: iluminación

**Qué muestra la captura 04** (`capturas/04_iluminacion_fondo_sobreexpuesto.png`):

- El panel *Fondo de referencia* se ve mucho más claro, casi sobreexpuesto, que el panel *Original*.
- La *Máscara* marca como sujeto un bloque blanco grande en el lado izquierdo, que es la pared. La persona sí sale completa, con los bordes de Canny en rojo.
- En la *Composición* aparecen manchas grises translúcidas sobre la pared: son estelas de esa pared "detectada".

**Causa probable.** La cámara cambió la exposición o el balance de blancos entre la calibración del fondo y el momento de la captura. Toda la pared quedó más oscura que en el fondo guardado y la diferencia superó el umbral. Coincide con la medición del inicio (el brillo cambia mucho mientras la exposición automática se ajusta) y con la hipótesis del usuario.

**Ideas para cuando se retome (no implementadas ni probadas):**

1. Fijar la exposición y el balance de blancos de la cámara. Primero se listan los controles reales con `v4l2-ctl -d /dev/video0 --list-ctrls`; los nombres cambian según el modelo (suelen ser `auto_exposure`, `exposure_time_absolute`, `white_balance_automatic`).
2. Recalibrar con `f` cuando la luz esté estable y con el encuadre vacío.
3. Compensar el brillo global antes de restar: escalar el fotograma para que su brillo medio en zonas de fondo iguale al del fondo de referencia, o comparar color normalizado (cromaticidad) en vez de valores BGR absolutos.
4. Actualizar el fondo despacio donde no hay sujeto (promedio móvil, `accumulateWeighted`) para seguir cambios lentos de luz.
5. Mejorar la iluminación del lugar: luz frontal y constante, sin contraluz.

**Cómo comprobarlo al retomar.** Medir el brillo medio del *Fondo de referencia* frente al *Original* en una zona sin persona. Añadir una prueba sintética con un cambio global de brillo (por ejemplo, +30 niveles en toda la imagen): hoy debería fallar, y debería pasar con la solución elegida.

## 5. Lo que no se pudo verificar

- La calidad del efecto con una persona real solo la vio el usuario: no se miraron ni guardaron imágenes de la cámara durante las pruebas.
- Las teclas `p` y `g` con la cámara.
- OpenCV 4 (no está instalado).
- Resoluciones mayores a 640×480 con la webcam.
