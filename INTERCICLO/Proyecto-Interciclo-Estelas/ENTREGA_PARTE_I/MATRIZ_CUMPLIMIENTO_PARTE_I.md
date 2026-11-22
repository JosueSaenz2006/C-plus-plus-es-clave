# Matriz final de cumplimiento: Parte I

> **Estado vigente (Etapa 6):** [REVISION_FINAL_PARTE_I.md](REVISION_FINAL_PARTE_I.md), secciones 1 y 4.
> Índice: [README.md](README.md) · Documento de control: [AUDITORIA_INTEGRADOR_COMPLETO.md](evidencias/docs/AUDITORIA_INTEGRADOR_COMPLETO.md) · Pendientes: [PENDIENTES.md](PENDIENTES.md)

Estado al cierre de la Etapa 5 (21 de noviembre de 2026), rama `feat/integrador-etapa5-entrega-parte1`. La fuente es la guía vigente del docente (`Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf`).

## Categorías

| Etiqueta | Significado |
|---|---|
| **VERIFICADO** | Ejecución real en el escritorio (RTX 3060) o pruebas automáticas que pasan |
| **EMULADOR** | Verificado solo en el emulador de Android 16 x86_64, sin OpenCL. **No es una validación en un teléfono** |
| **TELÉFONO** | Pendiente de un teléfono físico |
| **DOCUMENTACIÓN** | Hecho como borrador o guion; falta revisión, publicación, grabación o práctica |
| **NO IMPLEMENTADO** | No existe |

## 1. Rúbrica del proyecto (15 puntos × factor de sustentación)

| Criterio (peso) | Escritorio | Móvil | Evidencia principal | Lo que falta |
|---|---|---|---|---|
| 1. Arquitectura multiplataforma (20 %) | **VERIFICADO**: OpenCV y C++; OpenCL en la RTX; VTK | **EMULADOR**: el mismo núcleo C++ por JNI. **TELÉFONO**: GPU por OpenCL móvil | T26–T31, T32–T39, T40–T45; 11 pruebas instrumentadas | Un teléfono con OpenCL expuesto a las apps |
| 2. Calidad y diseño del efecto (25 %) | **VERIFICADO**: DoG propio con `filter2D` (tamaño **y peso**), 4 filtros, manipulación de píxeles y eco | **EMULADOR**: salida idéntica al núcleo (T40) | `EcoBoceto.cpp`; T17–T25, T45; informe, sección 7 | Revisión del estudiante |
| 3. Benchmark OpenCL / T-API (25 %) | **VERIFICADO**: Mat y UMat, saturación en vivo, ms en pantalla, tecla `b`, 6,7× a 14,0×, uso de la GPU | **EMULADOR**: controles, ms, % de CPU y benchmark de la app (solo CPU). **TELÉFONO**: comparación con OpenCL | `resultados/etapa2/`; `resultados/etapa5/emulador/` | Benchmark en el teléfono |
| 4. Integración 3D con VTK (30 %) | **VERIFICADO**: plano y prisma texturizados que giran; pinhole verificado (≤ 2,5 px); 72 FPS con PRIME | **EMULADOR**: original, efecto y pasos intermedios. **TELÉFONO** | `resultados/etapa3/`; capturas del emulador | Capturas en el teléfono |

## 2. Rúbrica del informe y video-blog (5 puntos)

| Criterio (peso) | Estado | Dónde |
|---|---|---|
| Descripción: introducción, problema, propuesta, conclusiones, bibliografía (35 %) | **DOCUMENTACIÓN**: borrador completo; faltan autores, la revisión del estudiante y la publicación | [INFORME_PARTE_I.md](INFORME_PARTE_I.md) |
| Resultados y gráficas: FPS GPU vs CPU, memoria en los dos modos, explicación matemática (25 %) | Escritorio **VERIFICADO** e incluido en el informe. Móvil **TELÉFONO** | Informe, secciones 7 y 9 |
| Redacción, citas a papers y esquema de la solución (20 %) | **DOCUMENTACIÓN**: 19 referencias (12 con DOI comprobado en Crossref y 7 páginas oficiales o documentos del docente); diagrama de arquitectura en Mermaid (exportarlo como imagen si la plataforma no lo dibuja) | Informe, sección 5 y referencias |
| Video en inglés con guion (20 %) | Guion: **DOCUMENTACIÓN** (inglés y traducción). Grabación: **NO IMPLEMENTADO** | [VIDEO_GUION_EN.md](video/VIDEO_GUION_EN.md), [VIDEO_GUION_ES.md](video/VIDEO_GUION_ES.md) |
| Informe en una herramienta Web 2.0 | **DOCUMENTACIÓN**: estructura lista; plataforma por confirmar con el docente | [WEB20_ESTRUCTURA.md](web20/WEB20_ESTRUCTURA.md) |

## 3. Requisitos del texto de la guía

| # | Requisito | Estado | Evidencia |
|---|---|---|---|
| 1 | Kernel propio que detecte bordes y efecto artístico tipo *Sketch* | **VERIFICADO** | DoG (`EcoBoceto.cpp:80–94`); T21 |
| 2 | Pipeline CPU (`Mat`) y T-API (`UMat` + `setUseOpenCL(true)`) | Escritorio **VERIFICADO**; móvil **EMULADOR** y **TELÉFONO** | T26–T31, T42 |
| 3 | App de escritorio en C++ con OpenCV | **VERIFICADO** | 45 de 45 pruebas |
| 4 | App móvil con JNI y C++ nativo | **EMULADOR**; **TELÉFONO** | `android/`; 11 de 11 |
| 5 | Demostrar en vivo el consumo de la GPU | **VERIFICADO** con evidencia; ensayo **DOCUMENTACIÓN** | `nvidia_smi_monitor.csv`; [GUIA_DEMOSTRACION.md](GUIA_DEMOSTRACION.md) |
| 6 | Aumentar el kernel en tiempo real para saturar | **VERIFICADO** (escritorio); **EMULADOR** (móvil) | Kernel DoG 3–31; bilateral 0–25 |
| 7 | Controles del **tamaño y peso** de los kernels | **VERIFICADO** (Etapa 5: peso g del DoG) | T45; barrita «Peso DoG»; deslizador en Android |
| 8 | Comparación en pantalla de ms CPU vs OpenCL | **VERIFICADO** (tecla `b`); móvil **EMULADOR** (CPU) y **TELÉFONO** (OpenCL) | `Principal.cpp:732`; botón de benchmark |
| 9 | 4 filtros + el diseñado | **VERIFICADO** | CLAHE, mediana, bilateral, dilatación + DoG |
| 10 | ms, RAM y recursos del sistema en las dos plataformas | Escritorio **VERIFICADO**. Android **EMULADOR**: ms, RAM, estado térmico y **% de CPU** (Etapa 5) | `resultados/etapa5/emulador/01_estelas_cpu.png` |
| 11 | Filtro propio, distinto al de otros grupos | **VERIFICADO**; sustentación **DOCUMENTACIÓN** | Banco de preguntas, H1 |
| 12 | Textura en `cv::viz` sobre una primitiva 3D | **VERIFICADO** | T32–T39; `vista3d_prisma_pantalla.mp4` |
| 13 | Diagrama de la solución, como la figura 4 | **DOCUMENTACIÓN** | Informe, figura 1 |
| 14 | Técnicas contra el ruido de iluminación | **VERIFICADO** | CLAHE, mediana, bilateral, umbral, morfología |
| 15 | Gráfica del efecto por manipulación de píxeles | **VERIFICADO** | Rampa del trazo, papel y suma del eco |
| 16 | Citar el código de terceros y el generado por LLMs | **DOCUMENTACIÓN**: declaración en el informe (sección 14 y anexo C); faltan los aportes del estudiante | Commits con `Co-Authored-By` |
| 17 | Funcionando en vivo en la semana de revisión del interciclo | **DOCUMENTACIÓN** (guía lista); **TELÉFONO** y cámara pendientes; fecha sin confirmar | [GUIA_DEMOSTRACION.md](GUIA_DEMOSTRACION.md) |
| 18 | Informe Web 2.0 y video-blog en inglés | **DOCUMENTACIÓN**; grabación **NO IMPLEMENTADO** | `docs/entrega/` |
| 19 | En el móvil: original, efecto final y pasos intermedios | **EMULADOR**; **TELÉFONO** | Capturas 02 y 03 del emulador |

## 4. Sustentación

| Elemento | Estado |
|---|---|
| Banco de 51 preguntas con respuestas enlazadas a archivo y línea | **DOCUMENTACIÓN**: listo; falta la práctica del estudiante |
| Guía de demostración con comandos y plan B | **DOCUMENTACIÓN**: lista; falta ensayarla con cámara y teléfono |
| Respuesta personal sobre el uso de IA (H4) | **NO IMPLEMENTADO**: la redacta el estudiante |
