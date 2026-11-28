# Demostración: ventanas para grabar con OBS

Esta carpeta tiene una copia de `Principal.cpp` para grabar el modo `--2d` en una pantalla de 1920×1080 con KDE Plasma (Wayland). Al abrir, las ventanas quedan así:

| Zona | Ventana |
|---|---|
| Izquierda | `Controles`, con todas las barritas visibles |
| Arriba a la derecha | `Depuracion`, con la cuadrícula de 6 etapas |
| Abajo a la derecha | `Composicion`, con los indicadores de rendimiento |

El original no cambia: `../Principal.cpp`, `build/vision.bin` y todo el procesamiento siguen igual.

## Por qué hacía falta

- **Con `WINDOW_AUTOSIZE`, la ventana no se puede redimensionar.** El OpenCV 4.14 del proyecto dibuja las ventanas con GTK3. Con ese modo, GTK no deja redimensionar la ventana ni escala la imagen (`modules/highgui/src/window_gtk.cpp`).
- **Una regla de KWin no alcanza.** Puede mover las ventanas, pero no achicar lo que muestran. Con una entrada de 768×576, `Composicion` mide 960×720 y `Depuracion` 1152×576: juntas suman 1296 px de alto, y la pantalla tiene 1080.
- **En Wayland, un programa no puede colocar sus propias ventanas,** así que `moveWindow` no hace nada. Por XWayland sí puede.

## Qué cambia respecto a `../Principal.cpp`

Solo la presentación de las ventanas, unas 30 líneas (`diff ../Principal.cpp Principal.cpp`):

- **`WINDOW_NORMAL` en lugar de `WINDOW_AUTOSIZE`** en las tres ventanas. GTK escala una copia de la imagen para mostrarla y conserva su proporción. La `Mat` no se modifica.
- **`GDK_BACKEND=x11,wayland`:** las ventanas van por XWayland y, si no lo hay, por Wayland. El valor se sobrescribe porque las terminales de VS Code heredan `GDK_BACKEND=wayland`.
- **`moveWindow` y `resizeWindow` con las medidas de esta pantalla** (línea 60 de `Principal.cpp`):
  - área útil de 1920×1050, porque el panel de Plasma ocupa 30 px;
  - barra de título de KWin de 28 px.

Los algoritmos, filtros, kernels, parámetros por defecto, OpenCL, VTK y Android no cambian. `CMakeLists.txt` compila el núcleo directamente desde la carpeta del proyecto, sin copiarlo.

## Compilar y ejecutar

Desde la carpeta del proyecto:

```bash
cmake -S DEMOSTRACION -B DEMOSTRACION/build && cmake --build DEMOSTRACION/build -j8
./DEMOSTRACION/build/vision_demo.bin 0 --2d           # cámara integrada
./DEMOSTRACION/build/vision_demo.bin video.mp4 --2d   # archivo de vídeo
```

Cierra la aplicación con `Esc` o `q`, no con la X de una ventana. Si cierras una ventana con la X, OpenCV la vuelve a abrir en el siguiente fotograma con `AUTOSIZE` y fuera de su sitio.

## Verificación (27/11/2026)

| Prueba | Resultado |
|---|---|
| Pantalla real (1920×1080, KDE Plasma, Wayland) con un vídeo de 768×576 | Captura de pantalla con la disposición de la tabla inicial |
| Pantalla real con la cámara integrada (640×480, 30 fps) | Abrió sin errores y procesó 32 494 fotogramas |
| KWin anidado (`kwin_wayland --virtual`) con la misma configuración de KWin y GTK | Antes y después comparados. Barra de título medida con `xprop _NET_FRAME_EXTENTS`: 28 px |
| Exportación con `--salida` y las ventanas abiertas | El vídeo sale a 768×576, la resolución de la entrada. Solo cambia el tamaño en pantalla |
| Compilación con `-Wall -Wextra` | Sin avisos |
| Modo 3D (sin `--2d`) | También abre |

## Limitaciones

- **Medidas fijas.** Con otra pantalla, otro panel u otra decoración de ventanas, hay que cambiar las constantes de la línea 60.
- **Franja negra en `Controles`.** Debajo de las barritas queda una franja negra: GTK reserva 240 px de imagen en una ventana que no muestra ninguna, y HighGUI no permite quitarla.
- **Tamaño manual, según el código de `window_gtk.cpp` (no probado).** GTK deja agrandar estas ventanas a mano, pero no achicarlas. Para volver a la disposición inicial, reinicia la aplicación.
- **Modo 3D.** `Controles` tiene 18 barritas y no cabe en 1080 px, igual que en el original.
- **Qué mediciones citar.** De esta copia solo valen los milisegundos del pipeline (subida, núcleo y bajada). Los FPS del bucle incluyen el escalado de las ventanas por XWayland. Las mediciones oficiales son las de `build/vision.bin`.

Esta adaptación se escribió con asistencia de IA (Claude), igual que el resto del proyecto (ver el README principal).
