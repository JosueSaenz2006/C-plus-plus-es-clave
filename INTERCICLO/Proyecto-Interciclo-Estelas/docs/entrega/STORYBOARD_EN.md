# Storyboard del video-blog en inglés

> Guion: [VIDEO_GUION_EN.md](VIDEO_GUION_EN.md) · Traducción: [VIDEO_GUION_ES.md](VIDEO_GUION_ES.md)

**Cómo leer este storyboard.**
- Cada toma corresponde a una sección del guion, en el mismo orden. El texto hablado es el de esa sección; no se repite aquí para que no se desincronice.
- La duración sale de las palabras narradas a unas 130 palabras por minuto. Total ≈ 7 min 49 s, más títulos.
- **Estado de cada material:**
  - **EXISTE:** el archivo ya está en el repositorio.
  - **GRABAR:** lo graba el usuario en su equipo.
  - **TELÉFONO (opcional):** grabación de la pantalla del teléfono físico, un Samsung Galaxy A56. El teléfono está medido, pero su pantalla no se ha grabado; grabarla es opcional y sin mostrar rostros.
- **Grabaciones que no existen y no se pueden inventar:** ninguna toma con webcam ni de la pantalla del teléfono físico (sus mediciones sí existen: informe, sección 9.6). El escritorio se graba con un **video de archivo** como entrada, y lo que sea del emulador debe llevar el rótulo «Android emulator».

## Tomas

| # | Tiempo | Texto hablado | Archivo o pantalla que se muestra | Estado |
|---|---|---|---|---|
| 1 | 0:00–0:44 | §1 *Opening and problem* (96 palabras) | `resultados/etapa1_original_referencia_boceto_t100.png`. Opcional: `resultados/etapa1_demo_eco.mp4` (5,7 s) | EXISTE |
| 2 | 0:44–1:28 | §2 *The effect, step by step* (96) | `resultados/etapa1_filtros_sin_con.png` y la ventana de depuración de cada filtro en la app de escritorio, con un video de archivo | Imagen: EXISTE. Ventana: GRABAR |
| 3 | 1:28–3:02 | §3 *The math of our kernel and the trail* (203) | `resultados/etapa1_kernel_dog_k11.png`, las fórmulas de la sección 7 del informe en pantalla y `resultados/etapa5/T45_trazo_peso_0.5_1.0_2.0.png` | EXISTE |
| 4 | 3:02–4:32 | §4 *CPU versus OpenCL* (196) | App de escritorio con video de archivo: barrita OpenCL, Kernel DoG a 31, Bilateral alto, tecla `b` y `nvidia-smi` al lado. Después `resultados/etapa2/grafica_fps_por_resolucion.png` y `grafica_carga_kernel_bilateral.png` | App: GRABAR. Gráficas: EXISTE |
| 5 | 4:32–5:44 | §5 *3D view with VTK* (156) | `resultados/etapa3/vista3d_prisma_pantalla.mp4` (15 s, pantalla real) y el prisma girado con el ratón, lanzado con PRIME | Clip: EXISTE. Ratón: GRABAR |
| 6 | 5:44–6:41 | §6 *Android app* (124) | App Eco Boceto: `resultados/app_eco_boceto/movimiento/camara_virtual_emulador_estelas.mp4` (cámara virtual del emulador, estelas cambiadas en directo), `resultados/app_eco_boceto/movimiento/secuencia_sintetica_estelas.mp4` (secuencia sintética de prueba) y `resultados/app_eco_boceto/emulador/03_panel_avanzado_vertical.png`. Rótulos «ANDROID EMULATOR · NO OpenCL» y «SYNTHETIC TEST SEQUENCE · not a camera». Sobreimpresión de evidencia textual: Xclipse 540 · OpenCL 3.0 · kernel 256/256. Opcional: la pantalla del Galaxy A56 grabada con `adb shell screenrecord`, sin rostros; si se usa, cambia la última frase de §6 | Emulador y secuencia sintética: EXISTE; teléfono: medido, sin grabación (TELÉFONO, opcional) |
| 7 | 6:41–7:49 | §7 *Results, limitations and conclusions* (147) | `resultados/etapa2/grafica_memoria_por_modo.png`, `resultados/etapa3/grafica_latencia_con_y_sin_vtk.png` y la tabla de ocho pares del Galaxy A56 (§9.8). Destacar bilateral 25 a 720p (2,36×), CPU gana seis casos y distinguir FPS de procesamiento de presentación | EXISTE |

**Clips de video que ya existen:**
- `resultados/etapa1_demo_eco.mp4` (5,7 s);
- `resultados/demo_comparacion.mp4` (5,7 s);
- `resultados/etapa3/vista3d_prisma_demo_fuera_de_pantalla.mp4` (5,7 s, render sintético fuera de pantalla);
- `resultados/etapa3/vista3d_prisma_pantalla.mp4` (15 s, pantalla real);
- `resultados/app_eco_boceto/movimiento/camara_virtual_emulador_estelas.mp4` (28 s, app Eco Boceto con la cámara virtual del emulador, rotulado);
- `resultados/app_eco_boceto/movimiento/secuencia_sintetica_estelas.mp4` (11,25 s, secuencia sintética de prueba, rotulada).

Las duraciones se midieron con `ffprobe`.

## Grabación con audio

1. **OBS Studio:** en Wayland, usar la fuente «Captura de pantalla (PipeWire)». Lienzo de 1920×1080 a 30 FPS y micrófono a 48 kHz. Graba antes 20 s de prueba para revisar la voz y que se lean los números de FPS y ms.
2. **Escritorio sin webcam:** `./build/vision.bin <video> --opencl`. Para la toma 5, anteponer `__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`. Para la toma 4, abrir al lado una terminal con `nvidia-smi pmon -s um`.
3. **Android:** `adb shell screenrecord --time-limit 60 /sdcard/estelas.mp4` y luego `adb pull /sdcard/estelas.mp4`. En el emulador, el rótulo es obligatorio. En el teléfono, que no aparezcan rostros.
4. **Privacidad:** antes de grabar, cierra el correo y cualquier ventana con datos personales.

## Exportación legible

- **Formato:** OBS graba en MKV. Para el video final:
  `ffmpeg -i grabacion.mkv -c:v libx264 -crf 20 -preset medium -pix_fmt yuv420p -c:a aac -b:a 160k -movflags +faststart video_final.mp4`
- **Comprobaciones:**
  - texto legible en una pantalla de portátil;
  - voz sin saturar;
  - duración de unos 8 minutos;
  - rótulos «Android emulator» donde corresponda.
- **Subtítulos:** opcionales. Se pueden generar a partir del guion.
- **Estado:** el video final **no existe todavía**. No se debe declarar grabado ni publicado hasta que lo esté.
