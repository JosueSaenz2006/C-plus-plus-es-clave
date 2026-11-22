#!/usr/bin/env python3
# PRODUCCION_VIDEO/construir_video.py
# Arma el video-blog de la Parte I con las secciones de escenas.json (las 7 de STORYBOARD_EN.md, más título y cierre).
# Usa los clips y figuras reales del repositorio, láminas generadas aquí y, si existen, tus grabaciones de OBS
# (grabaciones/S2_depuracion.mkv, ...) y tu narración (narracion/S1.wav ... S7.wav). Lo que falte se reemplaza por
# un marcador «POR GRABAR» y silencio: entonces el resultado es una previa, nunca un video final.
# Uso, desde esta carpeta (Python 3 con matplotlib; ffmpeg y ffprobe en el PATH):
#   python3 construir_video.py
import json
import subprocess
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

AQUI = Path(__file__).resolve().parent
PROYECTO = AQUI.parent
SALIDA = AQUI / "salida"
W, H, FPS, ALTO_UTIL = 1920, 1080, 30, 960  # los 120 px de abajo quedan para el rótulo
TINTA, FONDO, OSCURO = "#0b0b0b", "#fcfcfb", "#141414"
EXT_VIDEO = (".mkv", ".mp4", ".mov", ".webm")
EXT_AUDIO = (".wav", ".flac", ".mp3", ".m4a", ".ogg", ".opus")
X264 = ["-c:v", "libx264", "-preset", "veryfast", "-crf", "20", "-pix_fmt", "yuv420p", "-r", str(FPS)]


def ff(*args):
    subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", *map(str, args)], check=True)


def duracion(archivo):
    r = subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", str(archivo)],
                       capture_output=True, text=True, check=True)
    return float(r.stdout)


def buscar(carpeta, nombre, extensiones):
    return next((AQUI / carpeta / (nombre + e) for e in extensiones if (AQUI / carpeta / (nombre + e)).exists()), None)


def lamina(ruta, titulo, lineas, fondo=FONDO, tinta=TINTA):
    """Lámina de 1920x1080: título y líneas; las que empiezan con $ se dibujan como fórmula (mathtext)."""
    fig = plt.figure(figsize=(W / 100, H / 100), dpi=100, facecolor=fondo)
    fig.text(0.07, 0.84, titulo, fontsize=44, fontweight="bold", color=tinta, va="top")
    y = 0.66
    for linea in lineas:
        formula = linea.startswith("$")
        fig.text(0.07, y, linea, fontsize=44 if formula else 26, color=tinta, va="top")
        y -= 0.16 if formula else 0.085
    fig.savefig(ruta, dpi=100, facecolor=fondo)
    plt.close(fig)


def rotulo(ruta, texto):
    fig = plt.figure(figsize=(W / 100, H / 100), dpi=100)
    fig.text(0.02, 60 / H, texto, fontsize=25, color="white", va="center", ha="left",
             bbox=dict(boxstyle="round,pad=0.5", facecolor="black", alpha=0.8, edgecolor="none"))
    fig.savefig(ruta, dpi=100, transparent=True)
    plt.close(fig)


def toma(t, destino, faltan, autores):
    d, tipo, fuente = t["duracion"], t["tipo"], None
    if tipo == "grabacion":
        fuente = buscar("grabaciones", t["archivo"], EXT_VIDEO)
        if fuente is None:  # sin tu grabación: marcador visible, nunca metraje inventado
            faltan.append(f"grabaciones/{t['archivo']}.mkv · {t['descripcion']}")
            tipo, t = "tarjeta", dict(t, oscura=True, titulo="POR GRABAR · TO RECORD", lineas=[
                t["descripcion"], f"Archivo esperado: grabaciones/{t['archivo']}.mkv (ver GRABACION.md)",
                "Marcador de la previa: no es una grabación."])
    if tipo == "tarjeta":
        fuente = SALIDA / "tarjetas" / f"{destino.stem}.png"
        colores = (OSCURO, "white") if t.get("oscura") else (FONDO, TINTA)
        lamina(fuente, t["titulo"], [l.replace("{autores}", autores) for l in t["lineas"]], *colores)
    elif tipo in ("imagen", "clip"):
        fuente = PROYECTO / t["archivo"]
    entrada = {"imagen": ["-loop", "1", "-t", d], "tarjeta": ["-loop", "1", "-t", d],
               "clip": ["-stream_loop", "-1", "-t", d], "grabacion": []}[tipo]
    pad = "0x141414" if tipo in ("clip", "grabacion") else "0xfcfcfb"
    if tipo == "tarjeta":
        ajuste = f"scale={W}:{H},setsar=1,fps={FPS}"
    else:
        ajuste = (f"scale={W}:{ALTO_UTIL}:force_original_aspect_ratio=decrease,"
                  f"pad={W}:{H}:(ow-iw)/2:({ALTO_UTIL}-ih)/2:color={pad},setsar=1,fps={FPS}")
    if tipo == "grabacion":  # más corta que su hueco: congela el último cuadro; más larga: se recorta con -t
        ajuste = f"tpad=stop_mode=clone:stop_duration={d}," + ajuste
    filtro, extra = f"[0:v]{ajuste},format=yuv420p[v]", []
    if t.get("rotulo") and tipo != "tarjeta":
        extra = ["-i", SALIDA / "tarjetas" / f"{destino.stem}_rotulo.png"]
        rotulo(extra[1], t["rotulo"])
        filtro = f"[0:v]{ajuste}[b];[b][1:v]overlay=0:0,format=yuv420p[v]"
    ff(*entrada, "-i", fuente, *extra, "-filter_complex", filtro, "-map", "[v]", "-t", d, *X264, destino)


def seccion(s, faltan, autores):
    plan = sum(t["duracion"] for t in s["tomas"])
    narracion = buscar("narracion", s["id"], EXT_AUDIO) if s["id"].startswith("S") else None
    if s["id"].startswith("S") and narracion is None:
        faltan.append(f"narracion/{s['id']}.wav · tu voz para «{s['titulo']}» (VIDEO_GUION_EN.md)")
    escala = max(1.0, (duracion(narracion) + 1.0) / plan) if narracion else 1.0  # nunca se corta la voz
    partes = []
    for i, t in enumerate(s["tomas"], 1):
        partes.append(SALIDA / "tomas" / f"{s['id']}_{i:02d}.mp4")
        toma(dict(t, duracion=round(t["duracion"] * escala, 2)), partes[-1], faltan, autores)
    lista = SALIDA / "tomas" / f"{s['id']}.txt"
    lista.write_text("".join(f"file '{p.name}'\n" for p in partes), encoding="utf-8")
    solo_video = SALIDA / "tomas" / f"{s['id']}_video.mp4"
    ff("-f", "concat", "-safe", "0", "-i", lista, "-c", "copy", solo_video)
    total = round(plan * escala, 2)
    if narracion:
        audio = ["-i", narracion, "-filter_complex", "[1:a]loudnorm=I=-16:TP=-1.5:LRA=11,aresample=48000,apad[a]",
                 "-map", "0:v", "-map", "[a]"]
    else:
        audio = ["-f", "lavfi", "-i", "anullsrc=r=48000:cl=stereo", "-map", "0:v", "-map", "1:a"]
    salida = SALIDA / "secciones" / f"{s['id']}.mp4"
    ff("-i", solo_video, *audio, "-t", total, "-c:v", "copy", "-c:a", "aac", "-b:a", "160k", "-ac", "2", "-ar", "48000",
       salida)
    return salida, total


def main():
    escenas = json.loads((AQUI / "escenas.json").read_text(encoding="utf-8"))
    for carpeta in ("tomas", "secciones", "tarjetas"):
        (SALIDA / carpeta).mkdir(parents=True, exist_ok=True)
    autores = escenas.get("autores") or "[Authors: fill in escenas.json]"
    faltan, partes, total = [], [], 0.0
    for s in escenas["secciones"]:
        salida, d = seccion(s, faltan, autores)
        partes.append(salida)
        total += d
        print(f"{s['id']:>3}  {d:6.1f} s  {s['titulo']}")
    if not escenas.get("autores"):
        faltan.append("autores en escenas.json (lámina del título)")
    lista = SALIDA / "secciones" / "lista.txt"
    lista.write_text("".join(f"file '{p.name}'\n" for p in partes), encoding="utf-8")
    video = SALIDA / ("video_parte1_previa.mp4" if faltan else "video_parte1_final.mp4")
    ff("-f", "concat", "-safe", "0", "-i", lista, "-c", "copy", "-movflags", "+faststart", video)
    estado = [f"Video: salida/{video.name} · {total:.0f} s ({int(total // 60)} min {total % 60:.0f} s)",
              "Falta:" if faltan else "Completo: están todas las grabaciones, la narración y los autores."]
    estado += [f"  - {f}" for f in faltan]
    (SALIDA / "estado.txt").write_text("\n".join(estado) + "\n", encoding="utf-8")
    print("\n".join(estado))


if __name__ == "__main__":
    main()
