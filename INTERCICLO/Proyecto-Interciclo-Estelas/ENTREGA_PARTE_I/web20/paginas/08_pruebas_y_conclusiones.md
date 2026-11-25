# Pruebas, limitaciones y conclusiones

### 9.7 Pruebas automatizadas

*Tabla 9. Pruebas automatizadas. En la Etapa 6 se repitieron las de escritorio con OpenCV 4.14 (compilación limpia en la nueva ruta del proyecto: 45/45, sin avisos) y las 11 instrumentadas; OpenCV 5.0 y ASan son de la Etapa 5.*

| Conjunto | Resultado |
|---|---|
| Escritorio, OpenCV 4.14 | **45/45** (siluetas, eco y boceto, dual CPU/OpenCL, VTK fuera de pantalla, capa nativa de Android y peso del kernel), sin avisos de compilación |
| Escritorio, OpenCV 5.0 | **45/45** |
| ASan + UBSan | Sin errores en las pruebas del núcleo y de la capa nativa (T21–T25, T40–T45) |
| Android, emulador (Etapas 5–6) | **11/11** instrumentadas: JNI, parámetros, historial, errores, fallback sin OpenCL, peso del kernel, % de CPU y ciclo de vida (pausa, giro, recreación y cierre) |
| Android, emulador, interfaz Eco Boceto 1.2 (24 nov 2026) | **22/22** al cierre de calidad (tras **17/17** en la primera versión): las 11 anteriores, 10 de la interfaz (preset, selector, estelas, ↺, panel avanzado, Atrás, EN DIRECTO, backend real sin OpenCL, ayuda, permiso, pausa, giro y recreación) y 1 de movimiento con una secuencia sintética (estela de 0, 117 y 245 px con 1, 5 y 9 capas) |
| Android, emulador con cámara trasera y frontal, Eco Boceto 1.3 (24 nov 2026) | **31/31** en la versión final (`ProcesadorTest` 9, `CicloDeVidaTest` 2, `InterfazTest` 11, `EfectoEnMovimientoTest` 1 y `CambioDeCamaraTest` 8; evidencia en `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml`), tras **27/27** en la 1.3 inicial. En la primera ejecución de la 1.3 final se obtuvo **30/31** por una condición de carrera de la prueba del botón Atrás mientras se cerraba la ayuda; tras esperar a que la actividad recupere el foco, la segunda ejecución obtuvo **31/31** |
| Escritorio, regresión separada del cierre experimental (OpenCV 4.14) | **45/45** en una compilación nueva del proyecto experimental. [CTest](../../evidencias/resultados/app_eco_boceto/opencl_android_experimental/regresion_escritorio_experimental.txt) |
| Galaxy A56, variante experimental inicial | **13/13** físicas: JNI y movimiento (10), kernel/benchmark, fallback y cámaras. [Diagnóstico y evidencia](../../evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md) |
| Galaxy A56, variante experimental de cierre | **22/22** físicas: 21 regresiones pendientes de interfaz, ciclo de vida y cambio de cámara, más la repetición de la prueba experimental con ambas cámaras. [Instrumentación](../../evidencias/resultados/app_eco_boceto/opencl_android_experimental/regresion_android_cierre.txt) |

Los conteos de la versión estable y de la variante experimental corresponden a compilaciones y entornos distintos. La prueba experimental de cámaras se repitió en el cierre.

## 11. Limitaciones

- **Un solo teléfono.**
  - La validación móvil se limita al Galaxy A56. En la variante experimental, CPU es la opción inicial y OpenCL se selecciona manualmente.
  - Android informó estado térmico máximo «leve» en la sesión 1.2, «ninguno» en las sesiones 1.3 inicial y final y «ninguno» antes y después de los ocho pares del experimento. Falta caracterizar sesiones prolongadas con OpenCL.
  - Las 31 pruebas históricas de la 1.3 corresponden al emulador. La variante experimental tiene instrumentación propia en el Galaxy A56 (§9.7).
  - La cámara frontal da menos FPS que la trasera en la sesión vertical (23,8 frente a 29,4); la causa no está medida, y las sesiones del teléfono con distinta orientación, iluminación o escena no se comparan entre sí como equivalentes.
  - El espejo de la frontal, las estelas con las dos cámaras, las dos orientaciones y el ícono de ajustes los verificó el estudiante a simple vista en la 1.3 previa a las últimas correcciones, sin grabación ni capturas de su imagen; en el APK 1.3 final se verificó la barra horizontal en el teléfono y ambas orientaciones en el emulador, quedando pendiente su inspección visual vertical en el A56.
  - La validación histórica de recuperación simuló una avería en el emulador. Los cambios manuales de la 1.3 estable en el teléfono no provocaron recuperaciones falsas.
  - El camino con OpenCL de la capa nativa está validado en el escritorio (T42).
- **Hoy el portátil no tiene cámara** (`/dev/video*` no existe). La demostración en vivo del escritorio necesita una webcam; mientras tanto se usan videos de archivo.
- **Medición de memoria en la GPU:** la VRAM por proceso se mide con `nvidia-smi` en el escritorio; en Android no hay medida por proceso sin root.
- **Latencia interna:** la extremo a extremo de Android es interna de la app; no incluye el sensor ni la composición de la pantalla.
- **Calidad visual:** se evaluó con escenas sintéticas, videos de prueba y las imágenes reales de la Etapa 1. En el teléfono, el estudiante vio el efecto en vivo con la cámara real, pero no se grabó: falta grabar una escena real con cámara.

## 12. Conclusiones

1. **El efecto propio cumple los requisitos de la guía.** Es un boceto con un kernel DoG justificado (suma cero, aproxima el LoG, tamaño y peso controlables), cuatro filtros de clase y manipulación de píxeles, más un eco temporal ponderado.
2. **La T-API permite una sola implementación** para CPU y GPU con salida equivalente. Con OpenCL en la RTX 3060, el pipeline completo es 6,7× a 14,0× más rápido que la mejor CPU, transferencias incluidas, y la ventaja crece con la carga.
3. **Los speedups dependen de las condiciones.** Las transferencias, los estados de energía de la GPU y la elección de la CPU de referencia cambian el speedup de 1,0× a 14×. Medir bien exige `ocl::finish()`, calentamiento y reportar las condiciones.
4. **La visualización 3D cumple el modelo geométrico.** VTK texturiza el video en tiempo real sobre un plano y un prisma, y la proyección pinhole coincide con el render a menos de 2,5 px. En este portátil con Optimus, dibujar con la NVIDIA (PRIME) fue decisivo: de 25 a 72 FPS de presentación.
5. **El mismo núcleo C++ corre en Android por JNI.** La variante experimental verificó OpenCL y aceleró el bilateral 25 a 640×480 y 1280×720. El preset fue más rápido en CPU en ambas resoluciones. CPU sigue como opción inicial.

## 13. Trabajo futuro

- Replicar el benchmark en otros dispositivos Android y caracterizar sesiones prolongadas.
- La Parte II del integrador (reconocimiento de ASL con firmas de forma y FFT) reutilizará la arquitectura Android/JNI.

