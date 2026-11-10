#!/usr/bin/env python3
"""
Generador de recursos reproducibles para la Parte 1 de la Práctica 2:
1. textura.jpg: Patrón textil sintético de alta resolución (cuadros escoceses / tartán colorido).
2. video_prueba.mp4: Video de prueba sintético (640x480, 60 frames, 30 fps) que incluye:
   - Un sujeto/camiseta azul en movimiento para probar la segmentación HSV y reemplazo por textura.
   - Un cartel con trazos en color azul puro y rojo puro sobre fondo neutro para validar la
     desaparición/aparición mediante mezcla de canales: (1-α)·B + α·R.
   - Formas geométricas y bordes de alto contraste para verificar el lienzo de bordes (Canny/Sobel/Laplaciano).
"""

import os
import cv2
import numpy as np

DIR_ACTUAL = os.path.dirname(os.path.abspath(__file__))

def generar_textura():
    alto, ancho = 720, 1280
    textura = np.zeros((alto, ancho, 3), dtype=np.uint8)

    # Base con degradado cálido
    x = np.linspace(0, 1, ancho)
    y = np.linspace(0, 1, alto)
    xx, yy = np.meshgrid(x, y)
    textura[..., 0] = (np.sin(xx * 10) * 127 + 128).astype(np.uint8) # B
    textura[..., 1] = (np.cos(yy * 8) * 127 + 128).astype(np.uint8)  # G
    textura[..., 2] = (np.sin((xx + yy) * 12) * 127 + 128).astype(np.uint8) # R

    # Patrón de cuadros geométricos dorados/púrpuras
    rejilla_x = (np.arange(ancho) // 30) % 2
    rejilla_y = (np.arange(alto) // 30) % 2
    rejilla = np.bitwise_xor.outer(rejilla_y, rejilla_x)
    rejilla_3d = np.repeat(rejilla[:, :, np.newaxis], 3, axis=2)
    dorado = np.full_like(textura, (30, 200, 240), dtype=np.uint8)
    mezcla = cv2.addWeighted(textura, 0.4, dorado, 0.6, 0)
    textura = np.where(rejilla_3d == 1, mezcla, textura)

    # Añadir texto visible "UPS - TEXTURA DE PRUEBA"
    cv2.putText(textura, "UPS - TEXTURA DE PRUEBA", (100, 360),
                cv2.FONT_HERSHEY_DUPLEX, 2.0, (255, 255, 255), 4, cv2.LINE_AA)
    cv2.putText(textura, "PRACTICA 2 - VISION POR COMPUTADOR", (100, 430),
                cv2.FONT_HERSHEY_DUPLEX, 1.2, (0, 255, 255), 2, cv2.LINE_AA)

    ruta = os.path.join(DIR_ACTUAL, "textura.jpg")
    cv2.imwrite(ruta, textura)
    print(f"[OK] Generada textura: {ruta} ({ancho}x{alto})")

def generar_video_prueba():
    ancho, alto = 640, 480
    fps = 30
    total_frames = 90
    ruta = os.path.join(DIR_ACTUAL, "video_prueba.mp4")

    # Codec mp4v
    fourcc = cv2.VideoWriter_fourcc(*'mp4v')
    out = cv2.VideoWriter(ruta, fourcc, fps, (ancho, alto))

    if not out.isOpened():
        # Fallback a MJPG / avi
        ruta = os.path.join(DIR_ACTUAL, "video_prueba.avi")
        fourcc = cv2.VideoWriter_fourcc(*'MJPG')
        out = cv2.VideoWriter(ruta, fourcc, fps, (ancho, alto))

    for f in range(total_frames):
        t = f / fps
        # Fondo neutro grisáceo con leve degradado
        frame = np.full((alto, ancho, 3), 190, dtype=np.uint8)
        frame[:, :, 0] = np.clip(180 + np.sin(t) * 10, 0, 255).astype(np.uint8)

        # 1. Simulación de "Camiseta Azul" en movimiento para reemplazo dinámico (H ~ 100-125)
        # Centro oscilante
        cx = int(220 + 80 * np.sin(2 * np.pi * t / 2.5))
        cy = int(280 + 30 * np.cos(2 * np.pi * t / 2.5))
        
        # Dibujar torso / prenda azul (BGR: B alto ~ 220, G medio ~ 70, R bajo ~ 20)
        # En HSV: H ~ 110 (Azul), S ~ 230, V ~ 220
        cv2.rectangle(frame, (cx - 70, cy - 80), (cx + 70, cy + 90), (220, 70, 20), -1)
        # Cuello / brazos
        pts = np.array([[cx - 100, cy - 30], [cx - 70, cy - 80], [cx + 70, cy - 80], [cx + 100, cy - 30]], np.int32)
        cv2.fillPoly(frame, [pts], (210, 65, 15))

        # Cabeza (color piel: BGR 140, 180, 230 -> HSV no azul)
        cv2.circle(frame, (cx, cy - 120), 38, (140, 180, 230), -1)

        # 2. Cartel con marcas para efecto Canal B / Canal R (Ilustración 1 de la guía)
        # Fondo blanco del cartel
        cv2.rectangle(frame, (400, 60), (600, 260), (245, 245, 245), -1)
        cv2.rectangle(frame, (400, 60), (600, 260), (50, 50, 50), 2)

        # Marca 1: Cara o dibujo en AZUL PURO (BGR: 255, 0, 0)
        # En canal B: valor = 255 (brillante como el fondo blanco). En canal R: valor = 0 (oscuro, APARECE).
        cv2.circle(frame, (460, 140), 25, (255, 0, 0), 3) # Ojos y boca azul
        cv2.circle(frame, (452, 133), 4, (255, 0, 0), -1)
        cv2.circle(frame, (468, 133), 4, (255, 0, 0), -1)
        cv2.ellipse(frame, (460, 148), (12, 6), 0, 0, 180, (255, 0, 0), 2)
        cv2.putText(frame, "AZUL", (435, 190), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 0, 0), 1)

        # Marca 2: Cara o dibujo en ROJO PURO (BGR: 0, 0, 255)
        # En canal B: valor = 0 (oscuro). En canal R: valor = 255 (brillante, DESAPARECE).
        cv2.circle(frame, (540, 140), 25, (0, 0, 255), 3)
        cv2.circle(frame, (532, 133), 4, (0, 0, 255), -1)
        cv2.circle(frame, (548, 133), 4, (0, 0, 255), -1)
        cv2.ellipse(frame, (540, 148), (12, 6), 0, 0, 180, (0, 0, 255), 2)
        cv2.putText(frame, "ROJO", (515, 190), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 0, 255), 1)

        # Rótulo inferior del cartel
        cv2.putText(frame, "CARTEL DE CANALES", (415, 230), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (30, 30, 30), 1)

        # 3. Formas con bordes definidos para análisis de Canny / Sobel / Laplaciano
        cv2.rectangle(frame, (420, 320), (580, 420), (30, 180, 50), -1) # Verde oscuro
        cv2.circle(frame, (500, 370), 35, (230, 230, 30), 4) # Círculo cian/amarillo
        cv2.line(frame, (420, 320), (580, 420), (0, 0, 0), 2)

        # Marcas de tiempo en el video
        cv2.putText(frame, f"Frame {f+1:03d}/{total_frames:03d} (t={t:.2f}s)", (20, 30),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 0, 0), 1, cv2.LINE_AA)

        out.write(frame)

    out.release()
    print(f"[OK] Generado video de prueba sintético: {ruta} ({total_frames} frames, {ancho}x{alto})")

if __name__ == "__main__":
    os.makedirs(DIR_ACTUAL, exist_ok=True)
    generar_textura()
    generar_video_prueba()
