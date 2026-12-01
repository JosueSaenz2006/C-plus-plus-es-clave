#!/usr/bin/env python3
"""
Descargador y verificador de imágenes médicas reales para la Práctica 2, Parte 3.
Descarga tres estudios médicos verificables con licencia abierta (CC0 / CC-BY) desde Wikimedia Commons:
1. Radiografía de Tórax PA (Chest X-ray): Dr. Mikael Häggström (CC0 Public Domain)
2. Angiografía Coronaria (Coronary Angiogram): OpenStax College (CC BY 3.0)
3. Tomografía Axial de Tórax - Ventana Pulmonar (Chest CT): Ptrump16 (CC BY-SA 4.0)

Genera las versiones en escala de grises calibradas (512x512) y registra un manifiesto de procedencia
con sus hashes SHA-256 para total reproducibilidad e integridad académica.
"""

import os
import hashlib
import json
import urllib.request
import cv2
import numpy as np

DIR_DATOS = os.path.dirname(os.path.abspath(__file__))

ESTUDIOS = [
    {
        "id": "radiografia_torax",
        "tipo": "Radiografía de Tórax PA (CXR)",
        "fuente": "Wikimedia Commons / Dr. Mikael Häggström",
        "licencia": "CC0 1.0 Universal Public Domain",
        "url": "https://upload.wikimedia.org/wikipedia/commons/a/a1/Normal_posteroanterior_%28PA%29_chest_radiograph_%28X-ray%29.jpg",
        "descripcion": "Radiografía posteroanterior de tórax normal en proyección estándar de pie."
    },
    {
        "id": "angiografia_coronaria",
        "tipo": "Angiografía Coronaria por Cateterismo",
        "fuente": "Wikimedia Commons / OpenStax College (Anatomy & Physiology)",
        "licencia": "CC BY 3.0",
        "url": "https://upload.wikimedia.org/wikipedia/commons/5/53/2016_Occluded_Coronay_Arteries.jpg",
        "descripcion": "Angiografía fluoroscópica con agente de contraste yodado que visualiza árbol arterial coronario."
    },
    {
        "id": "tomografia_torax",
        "tipo": "Tomografía Computarizada Axial de Tórax (CT)",
        "fuente": "Wikimedia Commons / Ptrump16",
        "licencia": "CC BY-SA 4.0",
        "url": "https://upload.wikimedia.org/wikipedia/commons/4/4e/CT-Thorax-5.0-B70f-Lungs.jpg",
        "descripcion": "Corte tomográfico axial de tórax en ventana pulmonar mostrando parénquima y bronquios."
    }
]

def sha256_archivo(ruta):
    h = hashlib.sha256()
    with open(ruta, "rb") as f:
        while chunk := f.read(65536):
            h.update(chunk)
    return h.hexdigest()

def preparar():
    manifiesto = []
    print("Preparando imágenes médicas reales...")
    headers = {"User-Agent": "UPS-Vision-Practica2/1.0 (academic research)"}

    for estudio in ESTUDIOS:
        nombre_orig = f"{estudio['id']}_orig.jpg"
        ruta_orig = os.path.join(DIR_DATOS, nombre_orig)

        if not os.path.exists(ruta_orig):
            print(f"Descargando {estudio['tipo']} desde {estudio['url']}...")
            req = urllib.request.Request(estudio["url"], headers=headers)
            with urllib.request.urlopen(req, timeout=30) as resp, open(ruta_orig, "wb") as out:
                out.write(resp.read())

        hash_orig = sha256_archivo(ruta_orig)
        img_raw = cv2.imread(ruta_orig)
        if img_raw is None:
            raise RuntimeError(f"Error al decodificar la imagen: {ruta_orig}")

        # Normalizar a escala de grises y resolución estándar 512x512
        if len(img_raw.shape) == 3:
            img_gray = cv2.cvtColor(img_raw, cv2.COLOR_BGR2GRAY)
        else:
            img_gray = img_raw

        img_512 = cv2.resize(img_gray, (512, 512), interpolation=cv2.INTER_AREA)
        nombre_final = f"{estudio['id']}.png"
        ruta_final = os.path.join(DIR_DATOS, nombre_final)
        cv2.imwrite(ruta_final, img_512)
        hash_final = sha256_archivo(ruta_final)

        info = {
            "id": estudio["id"],
            "tipo": estudio["tipo"],
            "archivo_original": nombre_orig,
            "sha256_original": hash_orig,
            "archivo_procesado": nombre_final,
            "sha256_procesado": hash_final,
            "dimensiones": "512x512 uint8 escala de grises",
            "fuente": estudio["fuente"],
            "licencia": estudio["licencia"],
            "url": estudio["url"],
            "descripcion": estudio["descripcion"]
        }
        manifiesto.append(info)
        print(f"[OK] {estudio['id']}: {nombre_final} (SHA-256: {hash_final[:16]}...)")

    ruta_manifiesto = os.path.join(DIR_DATOS, "procedencia_imagenes_medicas.json")
    with open(ruta_manifiesto, "w", encoding="utf-8") as f:
        json.dump(manifiesto, f, indent=2, ensure_ascii=False)
    print(f"[OK] Manifiesto guardado en: {ruta_manifiesto}")

if __name__ == "__main__":
    preparar()
