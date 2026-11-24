# Pruebas, limitaciones y conclusiones

### 9.7 Pruebas automatizadas

*Tabla 9. Pruebas automatizadas. En la Etapa 6 se repitieron las de escritorio con OpenCV 4.14 (compilación limpia en la nueva ruta del proyecto: 45/45, sin avisos) y las 11 instrumentadas; OpenCV 5.0 y ASan son de la Etapa 5.*

| Conjunto | Resultado |
|---|---|
| Escritorio, OpenCV 4.14 | **45/45** (siluetas, eco y boceto, dual CPU/OpenCL, VTK fuera de pantalla, capa nativa de Android y peso del kernel), sin avisos de compilación |
| Escritorio, OpenCV 5.0 | **45/45** |
| ASan + UBSan | Sin errores en las pruebas del núcleo y de la capa nativa (T21–T25, T40–T45) |
| Android, emulador | **11/11** instrumentadas: JNI, parámetros, historial, errores, fallback sin OpenCL, peso del kernel, % de CPU y ciclo de vida (pausa, giro, recreación y cierre) |
| Android, emulador, interfaz Eco Boceto 1.2 (24 nov 2026) | **22/22**: las 11 anteriores, 10 de la interfaz (preset, selector, estelas, ↺, panel avanzado, Atrás, EN DIRECTO, backend real sin OpenCL, ayuda, permiso, pausa, giro y recreación) y 1 de movimiento con una secuencia sintética (estela de 0, 117 y 245 px con 1, 5 y 9 capas) |

## 11. Limitaciones

- **Sin teléfono físico todavía.**
  - El APK arm64-v8a está compilado, pero nunca se instaló en un dispositivo real.
  - No hay mediciones de un SoC real, ni de OpenCL móvil, ni de calor **[PENDIENTE: teléfono]**.
  - El emulador valida la app y el fallback sin OpenCL.
  - El camino con OpenCL de la capa nativa está validado en el escritorio (T42).
- **Hoy el portátil no tiene cámara** (`/dev/video*` no existe). La demostración en vivo del escritorio necesita una webcam; mientras tanto se usan videos de archivo.
- **Medición de memoria en la GPU:** la VRAM por proceso se mide con `nvidia-smi` en el escritorio; en Android no hay medida por proceso sin root.
- **Latencia interna:** la extremo a extremo de Android es interna de la app; no incluye el sensor ni la composición de la pantalla.
- **Calidad visual:** se evaluó con escenas sintéticas, videos de prueba y las imágenes reales de la Etapa 1. Falta grabar una escena real con cámara.

## 12. Conclusiones

1. **El efecto propio cumple los requisitos de la guía.** Es un boceto con un kernel DoG justificado (suma cero, aproxima el LoG, tamaño y peso controlables), cuatro filtros de clase y manipulación de píxeles, más un eco temporal ponderado.
2. **La T-API permite una sola implementación** para CPU y GPU con salida equivalente. Con OpenCL en la RTX 3060, el pipeline completo es 6,7× a 14,0× más rápido que la mejor CPU, transferencias incluidas, y la ventaja crece con la carga.
3. **Los speedups dependen de las condiciones.** Las transferencias, los estados de energía de la GPU y la elección de la CPU de referencia cambian el speedup de 1,0× a 14×. Medir bien exige `ocl::finish()`, calentamiento y reportar las condiciones.
4. **La visualización 3D cumple el modelo geométrico.** VTK texturiza el video en tiempo real sobre un plano y un prisma, y la proyección pinhole coincide con el render a menos de 2,5 px. En este portátil con Optimus, dibujar con la NVIDIA (PRIME) fue decisivo: de 25 a 72 FPS de presentación.
5. **El mismo núcleo C++ corre en Android por JNI.** Se verificó en un emulador; falta la validación en un teléfono con OpenCL.

## 13. Trabajo futuro

- Validar en un teléfono físico: OpenCL del fabricante, perfil por etapa y estrangulamiento térmico.
- La Parte II del integrador (reconocimiento de ASL con firmas de forma y FFT) reutilizará la arquitectura Android/JNI.

