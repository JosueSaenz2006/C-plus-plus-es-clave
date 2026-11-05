"""Selecciona y descarga 1000 imágenes por clase de Intel Image Classification.

Imágenes publicadas por Intel en Analytics Vidhya (DataHack) para un reto de
clasificación de escenas, distribuidas en Kaggle (puneet6060) y copiadas en
Hugging Face (sfarrukhm). Licencia no abierta: uso académico, sin redistribuir.
"""
import csv
import hashlib
import io
import json
import time
import urllib.error
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from datetime import date
from pathlib import Path

import numpy as np
from PIL import Image

REPO = "sfarrukhm/intel-image-classification"
CLASES = ["forest", "sea", "street"]
SEMILLA, N, FORMA = 2026, 1000, (150, 150, 3)
DATOS = Path(__file__).resolve().parent / "datos"


def leer(url):
    """GET con reintentos ante límites temporales del servidor."""
    for espera in (5, 15, 45, 135, 0):
        try:
            with urllib.request.urlopen(url, timeout=60) as r:
                return r.read()
        except urllib.error.HTTPError as e:
            if e.code not in (429, 500, 502, 503, 504) or not espera:
                raise
            time.sleep(espera)


info = json.loads(leer(f"https://huggingface.co/api/datasets/{REPO}"))
rev = info["sha"]  # revisión fija: la selección no cambia si el repositorio cambia
rng = np.random.default_rng(SEMILLA)
filas, vistos, disponibles = [], set(), {}
ex = ThreadPoolExecutor(8)  # descargas en paralelo; se evalúan en orden
for clase in CLASES:
    pref = f"data/seg_train/{clase}/"
    nombres = sorted(s["rfilename"][len(pref):] for s in info["siblings"]
                     if s["rfilename"].startswith(pref))
    disponibles[clase] = len(nombres)
    (DATOS / clase).mkdir(parents=True, exist_ok=True)
    orden = [nombres[k] for k in rng.permutation(len(nombres))]  # reproducible
    elegidas = 0
    for inicio in range(0, len(orden), 64):
        lote = orden[inicio:inicio + 64]
        urls = [f"https://huggingface.co/datasets/{REPO}/resolve/{rev}/{pref}{a}"
                for a in lote]
        for nombre, url, datos in zip(lote, urls, ex.map(leer, urls)):
            if elegidas == N:
                break
            sha = hashlib.sha256(datos).hexdigest()
            try:
                forma = np.asarray(Image.open(io.BytesIO(datos))).shape
            except OSError:
                forma = None
            motivo = ("ilegible" if forma is None else "duplicada" if sha in vistos
                      else "" if forma == FORMA else f"forma {forma}")
            if not motivo:
                (DATOS / clase / nombre).write_bytes(datos)
                vistos.add(sha)
                elegidas += 1
            filas.append([clase, nombre, sha, not motivo, motivo, url])
        if elegidas == N:
            break
    assert elegidas == N, (clase, elegidas)
    print(f"{clase}: {N} seleccionadas de {disponibles[clase]} disponibles")
ex.shutdown()

with open(DATOS / "manifiesto.csv", "w", newline="") as f:
    csv.writer(f).writerows([["clase", "archivo", "sha256", "seleccionada",
                              "motivo", "url"], *filas])
coincidencia = {c: round(100 * N / n) for c, n in disponibles.items()}
(DATOS / "procedencia.json").write_text(json.dumps({
    "conjunto": "Intel Image Classification (partición seg_train)",
    "origen": "Intel, reto de clasificación de escenas en Analytics Vidhya (DataHack)",
    "distribucion": ["https://www.kaggle.com/datasets/puneet6060/intel-image-classification",
                     f"https://huggingface.co/datasets/{REPO}"],
    "revision": rev,
    "licencia": "No abierta ('other'): uso académico, sin redistribuir las fotografías",
    "clases": CLASES, "imagenes_por_clase": N, "disponibles": disponibles,
    "semilla": SEMILLA, "criterios": "legible, RGB 150x150, SHA-256 no repetido",
    "fecha": date.today().isoformat(),
    "advertencia": ("Conjunto público: otra selección aleatoria de 1000 imágenes de la "
                    "misma clase coincidiría en promedio en este porcentaje; la "
                    "exclusividad frente a otros estudiantes no puede comprobarse."),
    "coincidencia_esperada_pct": coincidencia,
}, ensure_ascii=False, indent=1))
print("rechazadas:", sum(not f[3] for f in filas), "| revisión:", rev)
