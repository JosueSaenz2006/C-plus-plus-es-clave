# Producción del video-blog en inglés (Parte I)

> **Rama `produccion/entregables-parte1`.** Sale del commit `29eef56`; la rama de la Etapa 6 no se toca. Desde aquí no se publica ni se entrega nada.
>
> **Fuentes de las escenas:** `ENTREGA_PARTE_I/video/STORYBOARD_EN.md` y `VIDEO_GUION_EN.md`, con sus 7 secciones.
> - [`escenas.json`](escenas.json) las traduce a tomas con duración y rótulo.
> - [`construir_video.py`](construir_video.py) las arma con ffmpeg.
> - Comandos de grabación: [GRABACION.md](GRABACION.md).

## Estado de las escenas

**Previa ya generada:** `salida/video_parte1_previa.mp4`, de 7 min 57 s. Tiene los tiempos del storyboard, marcadores «POR GRABAR» y silencio. Sirve para ensayar la lectura.

| Sección | Tiempo | Visual listo (material real del repositorio) | Requiere tu participación |
|---|---|---|---|
| Título | 4 s | Lámina generada | Autores en `escenas.json` |
| §1 Opening and problem | 44 s | Clip de la Etapa 1 (escena sintética) y figura 4 | Narración |
| §2 The effect, step by step | 44 s | Figura 3 (20 s) | **Grabación S2** (24 s) y narración |
| §3 The math of our kernel and the trail | 1:34 | Figura 2, tres láminas con las fórmulas de §7 del informe y figura 5 (T45) | Narración |
| §4 CPU versus OpenCL | 1:30 | Figuras 7 y 8 (40 s) | **Grabación S4** (50 s) y narración |
| §5 3D view with VTK | 1:12 | Clip real de pantalla de la Etapa 3 (30 s) | **Grabación S5** (42 s) y narración |
| §6 Android app | 57 s | Clips de cámara virtual del emulador y secuencia sintética, más captura del panel avanzado, rotulados («ANDROID EMULATOR · NO OpenCL» y «SYNTHETIC TEST SEQUENCE · not a camera») | Narración. El teléfono (Galaxy A56, CPU) está medido; grabar su pantalla es opcional y sin rostros |
| §7 Results, limitations and conclusions | 1:08 | Figuras 9 y 11 y la lámina de limitaciones (§11 del informe) | Narración |
| Cierre | 6 s | Lámina generada | — |

**Resumen:**
- visualmente completas: §1, §3, §6 y §7, más título y cierre;
- con una grabación pendiente: §2, §4 y §5;
- todas las secciones necesitan tu narración en inglés.

## Uso

```bash
cd PRODUCCION_VIDEO
~/vision-computador/python/.venv/bin/python construir_video.py   # cualquier Python 3 con matplotlib; ffmpeg en el PATH
```

**Resultado:**
- sin grabaciones o sin narración: `salida/video_parte1_previa.mp4`;
- con todo: `salida/video_parte1_final.mp4` (H.264 1080p30 con AAC 48 kHz, `faststart`);
- `salida/estado.txt` lista lo que falta.

**Narración:** se normaliza a −16 LUFS. Si dura más que su sección, las tomas se estiran en proporción.

## Estructura

```
escenas.json         secciones del storyboard: tomas, duraciones, rótulos y textos de las láminas
construir_video.py   arma tomas, secciones y video con ffmpeg (sin TTS: la voz solo puede ser la tuya)
GRABACION.md         OBS con NVENC de la RTX 3060, comandos de la app, nvidia-smi y narración
entrada/             vtest.avi repetido 8 veces, porque la app se cierra al acabar el video   (git lo ignora)
grabaciones/         S2_depuracion.mkv, S4_cpu_opencl.mkv y S5_prisma_prime.mkv            (git lo ignora)
narracion/           S1.wav … S7.wav                                                         (git lo ignora)
salida/              secciones/*.mp4, tomas/, tarjetas/, estado.txt y el video               (git lo ignora)
```

**Edición manual en Kdenlive (opcional; está instalado):** importa `salida/secciones/T0.mp4`, `S1.mp4` … `S7.mp4` y `FIN.mp4` en ese orden y pon tu voz en una pista de audio. El script ya hace esa mezcla de forma automática.

## Privacidad (revisada el 21/11/2026)

**Material existente:** se revisaron cuadros de los 4 clips y las capturas usadas.
- No hay rutas, correos, credenciales ni datos personales.
- Los clips 3D muestran solo métricas de la app.
- Las capturas del emulador muestran la interfaz y la hora.
- Los metadatos de los MP4 solo indican el codificador.

**La previa:** se revisó una hoja de 12 cuadros, sin hallazgos.

**Tus grabaciones:** sigue la lista de privacidad de [GRABACION.md](GRABACION.md) (sección 0) antes de grabar.

## Web 2.0, en paralelo y sin publicar

`python3 docs/preparar_paquete_parte1.py` también genera:
- `ENTREGA_PARTE_I/web20/paginas/`: las 9 páginas de `WEB20_ESTRUCTURA.md`, sacadas del informe. Cada parte del informe aparece en una sola página, y el script lo comprueba.
- `ENTREGA_PARTE_I/web20/importar_notion.zip`: las mismas páginas con sus 13 imágenes, para importar como Markdown en Notion. Git no lo guarda.

**Antes de publicar:**
- completar las marcas [COMPLETAR] del informe y regenerar;
- obtener la aprobación del docente para la plataforma;
- revisar a mano las ecuaciones después de importar.
