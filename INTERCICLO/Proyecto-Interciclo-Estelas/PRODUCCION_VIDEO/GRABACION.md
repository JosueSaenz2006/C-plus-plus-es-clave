# Grabaciones pendientes (OBS + RTX 3060) y narración

> Proyecto de edición: [README.md](README.md) · Escenas: [escenas.json](escenas.json) · Storyboard: `ENTREGA_PARTE_I/video/STORYBOARD_EN.md`

**Qué falta:**
- **tres tomas de escritorio**, que graba el usuario;
- **la narración de las 7 secciones**, con su voz.

**Qué no se inventa:** ninguna toma de webcam ni grabación ficticia del teléfono. El portátil no tiene webcam; el teléfono físico (Samsung Galaxy A56) está medido en CPU, pero su pantalla no se grabó (grabarla es opcional y sin rostros). La entrada de las tomas de escritorio es el video de muestra de OpenCV `vtest.avi`.

## 0. Preparación (una vez)

**En Konsole, desde la carpeta del proyecto** (los comandos son de bash; el shell de inicio es fish):
```bash
bash
export PS1='$ '                      # prompt sin usuario ni ruta: así no aparecen en la grabación
cmake -S . -B build --fresh && cmake --build build -j8   # la carpeta cambió de lugar: --fresh rehace la caché de CMake
VIDEO=PRODUCCION_VIDEO/entrada/vtest_x8.mp4             # vtest.avi repetido 8 veces (ya preparado)
```

**Si falta `entrada/vtest_x8.mp4`** (la app se cierra al acabar el video, y `vtest.avi` solo dura 795 fotogramas):
```bash
mkdir -p PRODUCCION_VIDEO/entrada
ffmpeg -stream_loop 7 -i <fuentes de OpenCV>/samples/data/vtest.avi -an -c:v libx264 -crf 18 -pix_fmt yuv420p PRODUCCION_VIDEO/entrada/vtest_x8.mp4
```

**Privacidad, antes de cada toma:**
- en KDE, activa «No molestar» (bandeja del sistema → Notificaciones);
- graba **ventanas**, no la pantalla completa: así no salen el panel, el reloj ni otras ventanas;
- cierra el navegador, el correo y el explorador de archivos;
- para la GPU usa solo el comando `nvidia-smi` de la toma S4: no lista procesos ni rutas.

## 1. OBS 33 (una vez)

Abre OBS normal (`obs`), **sin** `prime-run`. Así la Intel dibuja OBS y la RTX 3060 solo codifica con NVENC, que es un bloque aparte. La grabación no compite con OpenCL ni con la CPU que se están midiendo.

1. **Ajustes → Vídeo:** resolución base y de salida 1920×1080, 30 FPS.
2. **Ajustes → Salida**, modo «Avanzado», pestaña Grabación:
   - formato **Matroska (.mkv)**, que no se pierde si algo falla;
   - codificador **NVIDIA NVENC H.264**, control de tasa **CQP 20**, preset **P5**, perfil high;
   - ruta: la carpeta `PRODUCCION_VIDEO/grabaciones/`.
3. **Ajustes → Audio:** 48 kHz. Silencia el micrófono en estas tomas; la voz se graba aparte.
4. **Fuente:** «Captura de pantalla (PipeWire)». En el diálogo de KDE elige **Ventana**. Para S4 agrega dos fuentes, la app y la terminal, lado a lado.
5. **Prueba:** graba 10 s y comprueba que se leen los ms y los FPS.

## 2. Tomas

Graba siempre unos segundos de más: el script recorta lo que sobra y, si falta, congela el último cuadro.

| Archivo en `grabaciones/` | Sección | Tiempo en el video | Contenido |
|---|---|---|---|
| `S2_depuracion.mkv` | §2 | ~24 s | Etapas del boceto con cada filtro apagado y encendido |
| `S4_cpu_opencl.mkv` | §4 | ~50 s | CPU frente a OpenCL en vivo, con `nvidia-smi` |
| `S5_prisma_prime.mkv` | §5 | ~42 s | Prisma girado con el ratón, dibujado por la RTX 3060 |

### S2: etapas del boceto (§2)

```bash
./build/vision.bin "$VIDEO" --2d
```

**Qué hacer:**
1. En la ventana «Controles», pon «Depuracion» en 1: se abre la ventana con las etapas del boceto.
2. Lleva «CLAHE», «Mediana», «Bilateral» y «Morfologia» a 0 y luego de vuelta a su valor, uno por uno, con 2–3 s por cambio.

**Ventanas que se graban:** la de etapas y, si cabe, «Controles».

### S4: CPU frente a OpenCL en la RTX 3060 (§4)

**Terminal A** (uso de la GPU, una línea por segundo):
```bash
nvidia-smi --query-gpu=pstate,utilization.gpu,clocks.sm,memory.used,pcie.link.gen.gpucurrent --format=csv -l 1
```

**Terminal B** (la app; también se graba, porque la tecla `b` escribe allí su comparación):
```bash
prime-run ./build/vision.bin "$VIDEO" --opencl
```
`prime-run` equivale a `__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`: la NVIDIA dibuja la vista y se mantiene en P0. Sin eso, OpenCL pasa de 2,5 a 13 ms (informe, tabla 7).

**Secuencia (~60 s):**
1. Con «OpenCL» en 1, muestra los ms del pipeline.
2. «OpenCL» en 0: los ms de la CPU.
3. Vuelve a 1.
4. Sube «Kernel DoG» a 31 y «Bilateral» a un valor alto: la CPU sube mucho y OpenCL casi nada.
5. Con la ventana de la app enfocada, pulsa `b` y espera el resultado en la terminal B.
6. Señala en la terminal A el estado P0 y el uso de la GPU.

### S5: prisma con PRIME (§5)

```bash
prime-run ./build/vision.bin "$VIDEO" --opencl --objeto prisma --giro 30
```

**Ratón:** el botón izquierdo gira, la rueda acerca, el botón central desplaza y `r` recentra. Unos 45 s.

**Ventana que se graba:** solo la ventana 3D.

## 3. Narración: tu voz, una sección por archivo

Lee cada sección de `ENTREGA_PARTE_I/video/VIDEO_GUION_EN.md` en su archivo:
```bash
mkdir -p PRODUCCION_VIDEO/narracion
pw-record --rate 48000 --channels 1 PRODUCCION_VIDEO/narracion/S1.wav   # Ctrl+C al terminar; repite con S2 … S7
pw-play PRODUCCION_VIDEO/narracion/S1.wav                                # escucharla
```

**Consejos:**
- micrófono a un palmo de la boca, en una habitación sin eco;
- deja 1 s de silencio al empezar.

Si una sección dura más que su tiempo, el script estira sus imágenes; nunca corta la voz. También sirven archivos `.flac`, `.mp3`, `.m4a` u `.ogg` con el mismo nombre.

## 4. Armar y revisar

```bash
cd PRODUCCION_VIDEO
~/vision-computador/python/.venv/bin/python construir_video.py   # cualquier Python 3 con matplotlib
```

**Resultado:** `salida/estado.txt` dice qué falta. Cuando no falta nada, el video es `salida/video_parte1_final.mp4` (H.264 1080p30 con AAC 48 kHz).

**Antes de subirlo a cualquier sitio:** míralo completo.

## 5. Opcional: movimiento real del emulador (siempre rotulado)

Para §6 bastan las capturas existentes. Si se quiere un clip del emulador:
```bash
~/Android/Sdk/emulator/emulator -avd estelas_api36 -camera-back emulated &
adb wait-for-device && adb install -r ENTREGA_PARTE_I/apk/app-x86_64-debug.apk
adb shell am start -n ups.giiata.estelas/.MainActivity
adb shell screenrecord --time-limit 40 /sdcard/S6_emulador.mp4 && adb pull /sdcard/S6_emulador.mp4 PRODUCCION_VIDEO/grabaciones/
```

**Para usarlo:** en `escenas.json`, cambia una toma de §6 por `{"tipo": "grabacion", "archivo": "S6_emulador", "duracion": 27, "descripcion": "Android emulator", "rotulo": "ANDROID EMULATOR (x86_64) · NO OpenCL · not a physical phone"}`. **Conserva el rótulo.**
