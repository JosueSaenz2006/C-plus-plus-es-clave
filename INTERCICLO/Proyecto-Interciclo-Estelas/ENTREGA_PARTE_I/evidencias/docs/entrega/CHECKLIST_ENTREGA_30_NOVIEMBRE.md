# Auditoría de Estado Congelado, Rúbrica Oficial y Checklist de Entrega (30 de noviembre de 2026)

> **Alcance:** exclusivamente **Parte I (Interciclo)** de **Eco Boceto 1.3** (`feat/eco-boceto-camera-switch`). Código de producción **congelado**; cero refactorizaciones; cero commits/merges/pushes automáticos.
> **Fuente normativa:** `Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf` (Práctica 2-2, Ing. Vladimir Robles Bykbaev, período octubre 2026 – febrero 2027).

---

## 1. Verificación del estado congelado (Fase 1)

### 1.1 Identidad del repositorio y artefactos

| Concepto | Valor verificado en disco |
|---|---|
| **Rama activa** | `feat/eco-boceto-camera-switch` |
| **Commit `HEAD`** | `c1fec53` (`c1fec53e8ac7f0e1c3f3a77ced8d9b9aa11fe3ec`) |
| **Cambios pendientes (sin commit)** | Árbol de trabajo con código Android 1.3 (Claude), evidencias 1.2/1.3 del Galaxy A56 y emulador, documentación actualizada y paquete `ENTREGA_PARTE_I/` regenerado. **Detenido antes del commit** hasta autorización. |
| **OpenCV principal (escritorio)** | **4.14.0** (`~/vision-computador/librerias/opencv-4.14.0-cuda`, con OpenCL, IPP, TBB y VTK 9.7.1) |
| **OpenCV secundario (compatibilidad)** | **5.0.0** (`/usr/lib/cmake/opencv5`, del sistema CachyOS) |
| **OpenCV Android SDK** | **4.14.0** (`opencv_java`, NDK `30.0.16248370`, CMake `3.22.1`, AGP `9.5.2`) |
| **APK ARM64 final (teléfono)** | `android/app/build/outputs/apk/debug/app-arm64-v8a-debug.apk` (y copia idéntica en `ENTREGA_PARTE_I/apk/`, ignorada por Git)<br>• Paquete: `ups.giiata.estelas` · Versión: `1.3-eco-boceto` (`versionCode=4`) · Permiso único: `android.permission.CAMERA`<br>• Tamaño: **27 716 802 bytes** · Firma debug v2: **Verificada** (`apksigner verify`)<br>• SHA-256: `78abac0d1c3a57814de7271ee2fd3509d19985f733d8ae90b74609d112f0fc6d` |
| **APK x86_64 final (solo emulador)** | `app-x86_64-debug.apk` · Tamaño: **63 535 673 bytes** · SHA-256: `16fe20f2867e6b534db9dfd5921be3f0405097a2b71ed1854d0750369e4eb68e` |
| **Privacidad verificada** | Todas las capturas personales de `resultados/app_eco_boceto/telefono_fisico/*.png` (incluida `02_vista_original.png`) y `CONTEXTO_ESTUDIO_CHATGPT/` + `.zip` excluidos por `.gitignore`, ausentes de `ENTREGA_PARTE_I/` y de `importar_notion.zip`. |

### 1.2 Correspondencia cronológica: código congelado ↔ APK ↔ benchmarks

| Artefacto / Fuente | Última modificación (`stat`) | Conclusión de correspondencia |
|---|---|---|
| Núcleo C++ (`EcoBoceto.*`, `Rendimiento.*`, `Vista3D.*`, `Principal.cpp`, `Utilidades.*`, `ProcesadorAndroid.*`, `native-lib.cpp`) | `2026-11-05` a **`2026-11-21 17:00:54`** | **Intacto desde Etapa 5.** |
| Binarios escritorio (`build/vision.bin`, `build/pruebas.bin`) | **`2026-11-21 17:07:14`** | Posteriores al último cambio C++. |
| Evidencia CTest (`resultados/ctest.txt`, `salida_pruebas.txt`, `reporte_pruebas.md`) | **`2026-11-21 17:10` – `17:27`** | Corresponden al código C++ congelado actual. |
| Benchmarks escritorio (`resultados/etapa2/benchmark/benchmark.md`, `etapa3/app_pantalla.txt`) | **`2026-11-21 20:15` – `20:42`** | Generados con el mismo código C++ congelado actual (sin modificaciones posteriores en `EcoBoceto`, `Rendimiento` ni `Vista3D`). |
| Últimas ediciones Android (`MainActivity.java`, `activity_main.xml`) | **`2026-11-24 19:45:46` – `19:45:58`** | Anteriores a la compilación final del APK. |
| **APK 1.3 final** (`app-arm64-v8a-debug.apk` y `app-x86_64-debug.apk`) | **`2026-11-24 19:47:06`** | **Compilado exactamente a partir del código actual congelado.** |
| **Registro físico 1.3 final** (`telefono_fisico_1.3/registro_20261124_195314.csv`) | **`2026-11-24 19:55`** | Producido por el APK `78abac0d…12f0fc6d` instalado en el Galaxy A56. |
| **XML 31/31 emulador** (`pruebas_instrumentadas_android16_1.3.xml`) | **`2026-11-24 19:56:17`** | Ejecutado sobre el APK 1.3 final (`tests="31" failures="0" errors="0"`). |

### 1.3 Distinción rigurosa de las 76 pruebas y validaciones (evidencia en disco vs. solo documentado)

| Conjunto | Tipo de respaldo actual | Evidencia verificable en disco | Notas de rigor |
|---|---|---|---|
| **45/45 pruebas de escritorio (OpenCV 4.14)** | **Ejecutado con evidencia primaria en disco** | `resultados/ctest.txt` (45/45 en 49,36 s), `resultados/salida_pruebas.txt`, `resultados/reporte_pruebas.md` | El código C++ no ha cambiado desde esa corrida (`17:00` < `17:27`). |
| **31/31 pruebas instrumentadas Android (emulador 1.3 final)** | **Ejecutado con evidencia primaria en disco** | `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml` (`ProcesadorTest` 9, `CicloDeVidaTest` 2, `InterfazTest` 11, `EfectoEnMovimientoTest` 1, `CambioDeCamaraTest` 8) | Incluye incidencia documentada: 1.ª corrida `30/31` por carrera de foco del botón Atrás; 2.ª corrida `31/31`. |
| **22/22 (1.2) y 11/11 (Etapa 5) instrumentadas** | **Ejecutado con evidencia histórica en disco** | `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16.xml` y `resultados/etapa5/emulador/pruebas_instrumentadas_android16.xml` | Conservados como historial de versiones previas. |
| **45/45 con OpenCV 5.0 y ASan + UBSan** | **Ejecutado anteriormente, solo documentado en texto** (sin log crudo en `resultados/`) | Documentado en `docs/PRUEBAS.md` (§A) y `docs/entrega/REVISION_FINAL_PARTE_I.md` (§6) | El código C++ no cambió después, pero conviene saber que el archivo de evidencia cruda es el de OpenCV 4.14. |
| **27/27 (1.3 inicial) y 17/17 (1.2 inicial)** | **Ejecutado anteriormente, solo documentado** | Documentado en `docs/APP_ECO_BOCETO.md` (§9) y `INFORME_PARTE_I.md` (§9.7) | Sustituidos por el XML final `31/31`. |
| **Galaxy A56 (1.2, 1.3 inicial, 1.3 final)** | **Ejecutado en teléfono físico con CSV + benchmark en disco (CPU)** | `telefono_fisico/registro_20261124_185633.csv`, `benchmark_20261124_190021/`, `telefono_fisico_1.3/registro_20261124_191811.csv` y `registro_20261124_195314.csv` | Solo CPU (`haveOpenCL()=0`). Sin `connectedDebugAndroidTest` en arm64. |
| **Comprobación visual del estudiante (1.3 inicial)** | **Observación personal a simple vista (sin grabación/captura)** | Declarada en `telefono_fisico_1.3/README.md`, `APP_ECO_BOCETO.md` y `INFORME_PARTE_I.md` | No presentar como prueba instrumentada. Inspección visual **vertical** del APK 1.3 final aún pendiente. |

---

## 2. Auditoría estricta de la rúbrica oficial (Fase 5)

**Criterio de auditoría:** ningún criterio se marca **Cumplido** solo porque exista código; requiere código + evidencia verificable + preparación real para evaluación/entrega.

### 2.1 Rúbrica del Proyecto — Parte I (15 puntos × Factor de Ponderación Individual 0,0–1,0)

| Criterio oficial | Ponderación | Implementación (congelada) | Evidencia verificable | Demostración durante la sustentación | Estado real | Riesgo de pérdida de puntos |
|---|---|---|---|---|---|---|
| **1. Arquitectura Multiplataforma** (OpenCV C++, OpenCL GPU escritorio y móvil, VTK escritorio) | **20 %** (3,0 pts) | Núcleo C++17 compartido (`EcoBoceto.cpp`), `Mat`/`UMat`, `cv::viz` en escritorio, JNI ARM64/x86_64 en Android. | 45/45 CTest, 31/31 XML emulador, `nvidia_smi_monitor.csv` (RTX 3060), CSV/benchmark Galaxy A56 (CPU). | Ejecutar `vision.bin` con PRIME + `nvidia-smi`, y mostrar Eco Boceto 1.3 en vivo en el Galaxy A56 enseñando el logcat `haveOpenCL()=0`. | **Parcialmente cumplido** | **Medio:** en el Galaxy A56 no existe runtime OpenCL utilizable (`haveOpenCL()=0`), por lo que la GPU móvil no se pudo demostrar. Mitigar demostrando honestamente el fallback, la declaración `libOpenCL.so` en manifiesto y la prueba T42. |
| **2. Calidad y Diseño del Efecto** (`filter2D`, manipulación de píxeles, diseño matemático justificado, ≥ 4 filtros de clase + filtro propio único) | **25 %** (3,75 pts) | Kernel DoG propio ($k=3..31$, peso $g=0{,}1..5{,}0$) + CLAHE, mediana, bilateral, dilatación + rampa/papel + eco temporal. | `EcoBoceto.cpp`, T17–T25, T45, figuras 2–5 del informe, clips `etapa1_demo_eco.mp4`, `secuencia_sintetica_estelas.mp4`, pruebas en A56. | En vivo: apagar/encender los 4 filtros en `Depuracion`, variar `Kernel DoG` y `Peso DoG`, mostrar estelas en A56 con trasera y frontal. | **Cumplido** (técnico) / **Parcial** si no hay webcam en escritorio | **Bajo:** la parte algorítmica es sólida. Si falta webcam en el portátil, usar `vtest.avi` aclarando que es archivo y mostrar cámara real en el A56. |
| **3. Benchmark OpenCL (T-API)** (`UMat` vs `Mat`, saturación en vivo, ms en pantalla, superioridad GPU/VRAM sobre CPU/RAM, controles en escritorio y móvil) | **25 %** (3,75 pts) | `EcoBocetoT<Mat|UMat>`, tecla `b`, saturación en vivo (`k=31, d=25`), `--benchmark` (23 configs × 3 pipelines), benchmark en la app Android. | `resultados/etapa2/benchmark/` (2 corridas: $6{,}7\times$ a $14{,}0\times$), gráficas 7–10, `app_cpu_vs_opencl.txt`, benchmark CPU del A56 (`18,45 ms`). | En escritorio con PRIME: alternar OpenCL, subir `k=31` y `d=25`, pulsar `b` con `nvidia-smi` al lado. En A56: mostrar panel Rendimiento y resultados guardados del benchmark CPU. | **Parcialmente cumplido** | **Medio:** en escritorio está 100 % demostrado; en móvil solo hay benchmark CPU (sin comparación CPU vs. GPU móvil). Además, si en la defensa se olvida lanzar con PRIME, los FPS caen a 25 y parece que OpenCL no acelera. |
| **4. Integración Espacial 3D (VTK)** (`cv::viz` con textura dinámica en escritorio, sin `imshow`; en móvil: original, efecto final y pasos intermedios) | **30 %** (4,5 pts; *baja a 15 % sin `cv::viz`*) | `Vista3D.cpp` (`WImage3D` plano + `WMesh` prisma rotando 6 caras), pinhole verificado $\le 2{,}45\text{ px}$; en Android: Original, Eco Boceto, Lado a lado y 9 Etapas. | T32–T39, `vista3d_prisma_pantalla.mp4`, `app_pantalla.txt` (71,9 FPS con PRIME), capturas emulador `02/03`, uso en vivo en A56. | Lanzar `prime-run ./build/vision.bin ... --opencl --objeto prisma --giro 30`, rotar con el ratón; en A56 alternar Original / Eco Boceto y abrir vista «Etapas del boceto» en el panel avanzado. | **Cumplido** (requiere ensayar pasos intermedios en el A56 en vivo) | **Bajo–Medio:** en el A56 no se guardaron capturas de la vista «Etapas» (solo Original/Eco Boceto); mostrar esa vista en vivo en el teléfono cierra el único detalle menor. |

### 2.2 Rúbrica del Informe y Video-Blog — Parte I (5 puntos en título / 4 puntos en subtítulo de la guía)

| Criterio oficial | Ponderación | Implementación actual | Evidencia verificable | Demostración / Entrega | Estado real | Riesgo de pérdida de puntos |
|---|---|---|---|---|---|---|
| **1. Descripción detallada** (introducción, problema, propuesta, conclusiones, bibliografía) + **Web 2.0** | **35 %** | Borrador completo en `INFORME_PARTE_I.md`, 9 páginas generadas en `ENTREGA_PARTE_I/web20/paginas/` y `importar_notion.zip`. | `INFORME_PARTE_I.md`, `web20/importar_notion.zip` (0 enlaces rotos), 19 referencias IEEE verificadas. | **Faltan** campos `[COMPLETAR]`/`[POR CONFIRMAR]` del estudiante y **publicar** en la herramienta Web 2.0 aprobada por el docente. | **Parcialmente cumplido** | **Alto si no se cierra:** entregar con marcas `[COMPLETAR]` o sin publicar el enlace Web 2.0 cuesta puntos directos. |
| **2. Resultados y gráficas en tiempo real** (FPS GPU vs CPU, memoria GPU vs CPU, explicación matemática del filtro) | **25 %** | §7 (ecuaciones), §9.1–§9.7 (tablas 5–9 y 8b), 13 figuras integradas (escritorio, VTK, emulador) y datos CPU del A56. | `resultados/etapa2/grafica_*.png`, `etapa3/grafica_*.png`, `etapa5/emulador/grafica_*.png`, CSVs del A56. | Verificar en la plataforma Web 2.0 que todas las fórmulas LaTeX y las 13 figuras se rendericen legibles. | **Cumplido** (en el borrador; pendiente verificar render Web 2.0) | **Bajo:** la parte cuantitativa y matemática es la más fuerte del informe. |
| **3. Redacción, citas a papers y esquema de la solución** | **20 %** | 19 citas IEEE (12 DOIs verificados en Crossref + 7 oficiales/docente), `fig01_arquitectura.png` y declaración de IA (§14 + Anexo C). | `bibliografia/VERIFICACION_REFERENCIAS.md`, `referencias.bib`, `resultados/etapa6/fig01_arquitectura.png`. | Completar en §14 los aportes personales del estudiante y confirmar declaración de responsabilidad. | **Parcialmente cumplido** | **Bajo–Medio:** falta únicamente completar los campos personales de autoría/IA del estudiante. |
| **4. Video-blog en inglés** (guion claro y conciso explicando los aspectos principales) | **20 %** | Guion EN/ES, storyboard sincronizado, `escenas.json`, `construir_video.py` y previa muda (`7:57`) listos. | `VIDEO_GUION_EN.md`, `STORYBOARD_EN.md`, `PRODUCCION_VIDEO/escenas.json`. | **NO grabado todavía:** faltan las 3 tomas de escritorio (`S2`, `S4`, `S5`), la narración en inglés (`S1–S7`), el render final y subirlo (p. ej. YouTube «no listado»). | **Pendiente** | **CRÍTICO (20 % completo del bloque informe/video):** es el mayor riesgo de pérdida de puntos hoy. |

### 2.3 Factor de Ponderación Individual (0,0 a 1,0 — Política de Sustentación)

- **Regla oficial:** $\text{Nota práctica} = (\text{Puntaje técnico sobre 15}) \times F_{\text{sustentación}}$. Incluso con 15/15 en el sistema, un factor $0{,}4$ reduce la nota a $6{,}0/15$.
- **Estado actual:** **Pendiente de práctica oral del estudiante.** Ya existen los materiales completos ([MANUAL_ESTUDIO_ECO_BOCETO_1_3.md](../../../MANUAL_ESTUDIO_ECO_BOCETO_1_3.md), [CODIGO_AVANZADO_EXPLICADO.md](CODIGO_AVANZADO_EXPLICADO.md), [BANCO_PREGUNTAS_SUSTENTACION.md](../../../BANCO_PREGUNTAS_SUSTENTACION.md) y [SIMULACRO_SUSTENTACION.md](../../../SIMULACRO_SUSTENTACION.md)).
- **Riesgo:** **MÁXIMO** si el estudiante no domina las ecuaciones, los 6 bloques avanzados y su respuesta personal sobre el uso de IA.

---

## 3. Checklist Priorizada de Entrega — 30 de noviembre de 2026 (Fase 7)

Ordenada estrictamente por **impacto en la calificación** (NO gastar tiempo en estética ni refactorizaciones).

### Prioridad 1 — CRÍTICA (riesgo alto de perder 20 %–50 % de la nota)

- [ ] **P1.1 Confirmaciones urgentes con el Ing. Vladimir Robles Bykbaev:**
  - Qué herramienta Web 2.0 acepta (Notion vs. Google Sites).
  - Qué archivos/enlaces exactos se suben al AVAC el 30 de noviembre (23:59).
  - Fecha y hora exacta de la demostración en vivo (semana de revisión de interciclo).
  - Número oficial de grupo (y si el bloque informe/video vale 5 o 4 puntos).
- [ ] **P1.2 Grabar y ensamblar el video-blog en inglés (`PRODUCCION_VIDEO/`):**
  - Poner los nombres de autores en `PRODUCCION_VIDEO/escenas.json`.
  - Grabar con OBS (NVENC, solo ventanas, sin datos personales; seguir `PRODUCCION_VIDEO/GRABACION.md`):
    1. `S2_depuracion.mkv` (~24 s): apagar/encender CLAHE, Mediana, Bilateral, Morfología.
    2. `S4_cpu_opencl.mkv` (~50 s): con `prime-run`, alternar OpenCL, saturar `k=31, d=25`, tecla `b` + terminal `nvidia-smi`.
    3. `S5_prisma_prime.mkv` (~42 s): con `prime-run`, girar prisma 3D con el ratón.
  - Grabar tu voz en inglés leyendo `ENTREGA_PARTE_I/video/VIDEO_GUION_EN.md`: `S1.wav` … `S7.wav`.
  - Ejecutar `construir_video.py`, revisar `salida/video_parte1_final.mp4` completo (voz, legibilidad y rótulos de emulador), subirlo como «no listado» y probar el enlace en ventana de incógnito.
- [ ] **P1.3 Completar marcas `[COMPLETAR]` y `[POR CONFIRMAR]` del informe y publicar Web 2.0:**
  - En `docs/entrega/INFORME_PARTE_I.md`: autores, grupo confirmado, otras herramientas de IA usadas, aportes personales exactos (qué revisaste, ejecutaste y cambiaste) y confirmación de responsabilidad.
  - En `docs/entrega/BANCO_PREGUNTAS_SUSTENTACION.md` (H4) y `docs/entrega/SIMULACRO_SUSTENTACION.md` (#11): escribir tu respuesta personal con tus propias palabras.
  - Regenerar el paquete (`python3 docs/preparar_paquete_parte1.py`), importar `importar_notion.zip` (o adaptar a Google Sites), verificar render de ecuaciones LaTeX y las 13 figuras, incrustar el enlace del video en la página `07_video_blog`, y probar el sitio en ventana de incógnito.
- [ ] **P1.4 Preparar la sustentación oral (Factor 0,0–1,0):**
  - Estudiar [MANUAL_ESTUDIO_ECO_BOCETO_1_3.md](../../../MANUAL_ESTUDIO_ECO_BOCETO_1_3.md) y los 6 bloques de [CODIGO_AVANZADO_EXPLICADO.md](CODIGO_AVANZADO_EXPLICADO.md).
  - Practicar en voz alta sin leer el [SIMULACRO_SUSTENTACION.md](../../../SIMULACRO_SUSTENTACION.md) (incluyendo los 4 ejercicios manuales y las preguntas sobre IA/autoría).

### Prioridad 2 — ALTA (necesaria para una demostración sin fallos y repositorio limpio)

- [ ] **P2.1 Inspección visual en vertical en el Samsung Galaxy A56:**
  - Abrir el APK 1.3 final ya instalado (`78abac0d…12f0fc6d`) en **vertical**, confirmar a simple vista que el ícono de ajustes queda entero y probar la vista «Etapas del boceto» en el panel avanzado para enseñarla en vivo al docente.
- [ ] **P2.2 Ensayo completo de la demostración en vivo (con `GUIA_DEMOSTRACION.md`):**
  - Comprobar cargador conectado, `nvidia-smi`, `prime-run ./build/vision.bin ...`, tecla `b` y prisma VTK rotando.
  - Si consigues una webcam USB, probar `./build/vision.bin 0` (si no, tener listo `PRODUCCION_VIDEO/entrada/vtest_x8.mp4` y un vídeo propio de escena real).
  - En el Galaxy A56: probar Original / Eco Boceto, barra de estelas, cambio trasera ↔ frontal, vista «Etapas del boceto» y panel Rendimiento (mostrando `CPU` honestamente).
- [x] **P2.3 Exclusión de capturas personales y commit local en `feat/eco-boceto-camera-switch`:**
  - Todas las capturas personales `telefono_fisico/*.png` (incluida `02_vista_original.png`) y `CONTEXTO_ESTUDIO_CHATGPT/` + `.zip` quedaron excluidas por `.gitignore`, conservando los CSV, el benchmark y los `README.md`.
  - Commit local autorizado exclusivamente en `feat/eco-boceto-camera-switch` (sin merge, push ni reescritura de historial).

### Prioridad 3 — INVENTARIO DE ENTREGABLES (qué tenemos vs. qué falta)

| Entregable | Estado | Evidencia actual verificada | Qué falta exactamente |
|---|---|---|---|
| **Informe técnico** | Casi listo (90 %) | `docs/entrega/INFORME_PARTE_I.md` + copia en `ENTREGA_PARTE_I/INFORME_PARTE_I.md` (0 enlaces rotos, 290 enlaces) | Rellenar 5 marcas `[COMPLETAR]`/`[POR CONFIRMAR]` del estudiante y regenerar paquete. |
| **Blog / Web 2.0** | Preparado, **sin publicar** | `ENTREGA_PARTE_I/web20/paginas/` (9 `.md`) + `importar_notion.zip` (22 entradas, íntegro) | Confirmar plataforma con el docente, importar, revisar ecuaciones y publicar URL. |
| **Video en inglés** | **Sin grabar** (guion listo) | `VIDEO_GUION_EN.md`, `STORYBOARD_EN.md`, `PRODUCCION_VIDEO/escenas.json` válido | Grabar S2/S4/S5 + voz S1–S7, generar MP4 final y subir enlace. |
| **Código fuente** | **Congelado y verificado** | C++17 + Android JNI (`ENTREGA_PARTE_I/codigo/` con `CMakeLists.txt` portable, 45/45 + 31/31) | Solo commit local cuando autorices. |
| **APK Android** | **Compilado y validado** | `app-arm64-v8a-debug.apk` (`78abac0d…12f0fc6d`, 27,7 MB) y `app-x86_64-debug.apk` (63,5 MB) + `apk/README.md` | Inspección visual vertical del usuario en A56 (sin recompilar). |
| **Capturas** | **Listas y limpias** | 42 figuras en `ENTREGA_PARTE_I/figuras/` (escritorio, VTK, emulador y secuencia sintética; 0 imágenes privadas) | Nada obligatorio (captura de «Etapas» en A56 es opcional, sin rostros). |
| **Gráficas** | **Listas** | 6 gráficas en `resultados/etapa2/`, `etapa3/` y `etapa5/emulador/` | Opcional: correr `docs/graficas_etapa4.py` sobre `registro_20261124_185633.csv` del A56 (baja prioridad). |
| **Resultados y logs** | **Completos** | `benchmark.csv/.md` (2 corridas), `nvidia_smi_monitor.csv`, `app_pantalla.txt`, `ctest.txt`, XML `31/31`, CSVs y benchmark del A56 | Nada. |
| **Bibliografía** | **Completa y verificada** | 19 referencias IEEE en `ENTREGA_PARTE_I/bibliografia/` (`REFERENCIAS.md`, `VERIFICACION_REFERENCIAS.md`, `referencias.bib`) | Nada (salvo añadir citas si agregas material nuevo). |
| **Demostración VTK** | **Verificada** | `Vista3D.cpp`, T32–T39, `vista3d_prisma_pantalla.mp4`, 71,9 FPS con PRIME | Ensayar comando `prime-run` antes de la defensa y llevar cargador. |
| **Subida a AVAC** | **Pendiente** | Fecha límite: **lunes 30 de noviembre de 2026, 23:59** | Subir con margen (28 o 29 de noviembre) para evitar retrasos de último minuto. |
