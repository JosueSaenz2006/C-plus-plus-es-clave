#!/usr/bin/env python3
"""Recursos reproducibles de la Parte 1 (sin cámara):
1. textura.jpg: patrón sintético 1280x720 (degradados + cuadros dorados + rótulos).
2. video_prueba.mp4: 640x480, 90 fotogramas a 30 FPS con una prenda azul en movimiento (segmentación HSV),
   un cartel con caras azul pura y roja pura ((1-α)·B + α·R) y formas de alto contraste (lienzo de bordes)."""
from pathlib import Path
import cv2
import numpy as np

DIR = Path(__file__).resolve().parent

def generar_textura():
    alto, ancho = 720, 1280
    xx, yy = np.meshgrid(np.linspace(0, 1, ancho), np.linspace(0, 1, alto))
    textura = (np.dstack([np.sin(xx * 10), np.cos(yy * 8), np.sin((xx + yy) * 12)]) * 127 + 128).astype(np.uint8)
    rejilla = np.bitwise_xor.outer((np.arange(alto) // 30) % 2, (np.arange(ancho) // 30) % 2)  # cuadros de 30 px
    mezcla = cv2.addWeighted(textura, 0.4, np.full_like(textura, (30, 200, 240)), 0.6, 0)     # tono dorado
    textura = np.where(rejilla[..., None] == 1, mezcla, textura)
    cv2.putText(textura, "UPS - TEXTURA DE PRUEBA", (100, 360), cv2.FONT_HERSHEY_DUPLEX, 2.0,
                (255, 255, 255), 4, cv2.LINE_AA)
    cv2.putText(textura, "PRACTICA 2 - VISION POR COMPUTADOR", (100, 430), cv2.FONT_HERSHEY_DUPLEX, 1.2,
                (0, 255, 255), 2, cv2.LINE_AA)
    cv2.imwrite(str(DIR / "textura.jpg"), textura)
    print(f"[OK] Generada textura: {DIR / 'textura.jpg'} ({ancho}x{alto})")

def generar_video_prueba():
    ancho, alto, fps, total = 640, 480, 30, 90
    ruta = DIR / "video_prueba.mp4"
    out = cv2.VideoWriter(str(ruta), cv2.VideoWriter_fourcc(*"mp4v"), fps, (ancho, alto))
    if not out.isOpened():
        raise RuntimeError(f"OpenCV no puede escribir {ruta} con el códec mp4v")
    for f in range(total):
        t = f / fps
        frame = np.full((alto, ancho, 3), 190, dtype=np.uint8)
        frame[:, :, 0] = np.clip(180 + np.sin(t) * 10, 0, 255).astype(np.uint8)  # fondo gris con leve variación en B
        # 1. Prenda azul en movimiento (BGR 220,70,20 -> H≈110, S≈230, V≈220), cuello/brazos y cabeza color piel
        cx, cy = int(220 + 80 * np.sin(2 * np.pi * t / 2.5)), int(280 + 30 * np.cos(2 * np.pi * t / 2.5))
        cv2.rectangle(frame, (cx - 70, cy - 80), (cx + 70, cy + 90), (220, 70, 20), -1)
        hombros = np.array([[cx - 100, cy - 30], [cx - 70, cy - 80], [cx + 70, cy - 80], [cx + 100, cy - 30]], np.int32)
        cv2.fillPoly(frame, [hombros], (210, 65, 15))
        cv2.circle(frame, (cx, cy - 120), 38, (140, 180, 230), -1)
        # 2. Cartel de canales (Ilustración 1 de la guía): la cara azul aparece en el canal R y la roja en el canal B
        cv2.rectangle(frame, (400, 60), (600, 260), (245, 245, 245), -1)
        cv2.rectangle(frame, (400, 60), (600, 260), (50, 50, 50), 2)
        for x, color, nombre in ((460, (255, 0, 0), "AZUL"), (540, (0, 0, 255), "ROJO")):
            cv2.circle(frame, (x, 140), 25, color, 3)
            cv2.circle(frame, (x - 8, 133), 4, color, -1)
            cv2.circle(frame, (x + 8, 133), 4, color, -1)
            cv2.ellipse(frame, (x, 148), (12, 6), 0, 0, 180, color, 2)
            cv2.putText(frame, nombre, (x - 25, 190), cv2.FONT_HERSHEY_SIMPLEX, 0.5, color, 1)
        cv2.putText(frame, "CARTEL DE CANALES", (415, 230), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (30, 30, 30), 1)
        # 3. Formas de alto contraste para Canny / Sobel / Laplaciano
        cv2.rectangle(frame, (420, 320), (580, 420), (30, 180, 50), -1)
        cv2.circle(frame, (500, 370), 35, (230, 230, 30), 4)
        cv2.line(frame, (420, 320), (580, 420), (0, 0, 0), 2)
        cv2.putText(frame, f"Frame {f+1:03d}/{total:03d} (t={t:.2f}s)", (20, 30),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 0, 0), 1, cv2.LINE_AA)
        out.write(frame)
    out.release()
    print(f"[OK] Generado video de prueba sintético: {ruta} ({total} frames, {ancho}x{alto})")

if __name__ == "__main__":
    generar_textura()
    generar_video_prueba()
