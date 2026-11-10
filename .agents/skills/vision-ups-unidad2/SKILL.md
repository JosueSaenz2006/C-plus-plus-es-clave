---
name: vision-ups-unidad2
description: >
  Directrices académicas e ingenieriles para el desarrollo, auditoría y entrega
  de la Práctica 2 de Visión por Computador en la Universidad Politécnica Salesiana (UPS).
  Cubre: segmentación HSV, álgebra continua en C++17/OpenCV 5, modulación de canales,
  filtros espaciales y Canny en Python, morfología matemática en imágenes médicas
  con aritmética segura, e informes reproducibles en LaTeX IEEEtran.
---

# Skill Académica: Visión por Computador UPS — Unidad 2

Esta skill establece los principios metodológicos y técnicos obligatorios para la Práctica 2:

## 1. Principio Fundamental
- Cumplimiento estricto de la rúbrica oficial documentada en `references/rubrica-unidad2.md`.
- No inventar datos, ejecuciones ni métricas.
- Priorizar código ejecutable real, verificación matemática y trazabilidad.

## 2. Parte 1 (C++ / OpenCV)
- Aritmética matricial pura en `CV_32F` mediante `cv::multiply`.
- Máscara $\beta \in [0, 1]$ con suavizado gaussiano anti-aliasing.
- Modulación de canales $(1-\alpha)B + \alpha R$.
- 10 pruebas matemáticas autónomas ejecutables con CTest.
- Grabación de video nativa con códec MJPG.

## 3. Parte 2 (Ruido, Filtros y Canny en Python)
- 2 ruidos (Poisson, Uniforme) $\times$ 3 filtros (Gauss, Mediana, Bilateral) $\times$ 2 kernels ($3\times 3, 7\times 7$) = 24 configuraciones.
- Umbrales de Canny fijos y constantes ($T_l=50, T_h=130$).
- Evaluación con métricas objetivas (PSNR, SSIM, $F_1$-score con radio de tolerancia $r=2$).

## 4. Parte 3 (Morfología en Imágenes Médicas)
- 3 imágenes reales verificadas con hash criptográfico y licencia Creative Commons.
- Kernels elípticos $5\times 5$, $15\times 15$, $37\times 37$.
- Realce $Original + TopHat - BlackHat$ en `np.int32`.
- Otsu sobre original y realzada.
- Advertencia clínica sobre no equivalencia diagnóstica.

## 5. Informe Académico
- Formato oficial UPS (IEEEtran doble columna en español).
- Trazabilidad explícita de los 5 criterios de rúbrica.
- Enlace a video físico claramente indicado o marcado como pendiente de registro por el estudiante.
