#!/usr/bin/env python3
"""Descarga (solo si faltan) y prepara los tres estudios médicos reales de la Parte 3, con licencia abierta
(Wikimedia Commons): radiografía de tórax PA (CC0), angiografía coronaria (CC BY 3.0) y TC de tórax (CC BY-SA 4.0).
Genera las versiones 512x512 en escala de grises y el manifiesto de procedencia con hashes SHA-256."""
import hashlib, json, urllib.request
from pathlib import Path
import cv2

DIR = Path(__file__).resolve().parent
ESTUDIOS = [
    {"id": "radiografia_torax", "tipo": "Radiografía de Tórax PA (CXR)",
     "fuente": "Wikimedia Commons / Dr. Mikael Häggström", "licencia": "CC0 1.0 Universal Public Domain",
     "url": "https://upload.wikimedia.org/wikipedia/commons/a/a1/Normal_posteroanterior_%28PA%29_chest_radiograph_%28X-ray%29.jpg",
     "descripcion": "Radiografía posteroanterior de tórax normal en proyección estándar de pie."},
    {"id": "angiografia_coronaria", "tipo": "Angiografía Coronaria por Cateterismo",
     "fuente": "Wikimedia Commons / OpenStax College (Anatomy & Physiology)", "licencia": "CC BY 3.0",
     "url": "https://upload.wikimedia.org/wikipedia/commons/5/53/2016_Occluded_Coronay_Arteries.jpg",
     "descripcion": "Angiografía fluoroscópica con agente de contraste yodado que visualiza árbol arterial coronario."},
    {"id": "tomografia_torax", "tipo": "Tomografía Computarizada Axial de Tórax (CT)",
     "fuente": "Wikimedia Commons / Ptrump16", "licencia": "CC BY-SA 4.0",
     "url": "https://upload.wikimedia.org/wikipedia/commons/4/4e/CT-Thorax-5.0-B70f-Lungs.jpg",
     "descripcion": "Corte tomográfico axial de tórax en ventana pulmonar mostrando parénquima y bronquios."},
]

def sha256(ruta):
    return hashlib.sha256(ruta.read_bytes()).hexdigest()

def preparar():
    manifiesto = []
    print("Preparando imágenes médicas reales...")
    for e in ESTUDIOS:
        original, procesada = DIR / f"{e['id']}_orig.jpg", DIR / f"{e['id']}.png"
        if not original.exists():
            print(f"Descargando {e['tipo']} desde {e['url']}...")
            agente = {"User-Agent": "UPS-Vision-Practica2/1.0 (academic research)"}
            with urllib.request.urlopen(urllib.request.Request(e["url"], headers=agente), timeout=30) as respuesta:
                original.write_bytes(respuesta.read())
        img = cv2.imread(str(original))  # siempre BGR de 3 canales
        if img is None:
            raise RuntimeError(f"Error al decodificar la imagen: {original}")
        gris = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
        cv2.imwrite(str(procesada), cv2.resize(gris, (512, 512), interpolation=cv2.INTER_AREA))
        manifiesto.append({"id": e["id"], "tipo": e["tipo"],
                           "archivo_original": original.name, "sha256_original": sha256(original),
                           "archivo_procesado": procesada.name, "sha256_procesado": sha256(procesada),
                           "dimensiones": "512x512 uint8 escala de grises", "fuente": e["fuente"],
                           "licencia": e["licencia"], "url": e["url"], "descripcion": e["descripcion"]})
        print(f"[OK] {e['id']}: {procesada.name} (SHA-256: {manifiesto[-1]['sha256_procesado'][:16]}...)")
    ruta = DIR / "procedencia_imagenes_medicas.json"
    ruta.write_text(json.dumps(manifiesto, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"[OK] Manifiesto guardado en: {ruta}")

if __name__ == "__main__":
    preparar()
