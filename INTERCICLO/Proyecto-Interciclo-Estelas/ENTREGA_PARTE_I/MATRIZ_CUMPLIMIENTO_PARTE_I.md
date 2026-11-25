# Matriz final de cumplimiento: Parte I

> **Estado vigente:** esta matriz, actualizada el 24 de noviembre de 2026 con el teléfono físico. El de la Etapa 6 está en [REVISION_FINAL_PARTE_I.md](REVISION_FINAL_PARTE_I.md), secciones 1 y 4.
> Índice: [README.md](README.md) · Documento de control: [AUDITORIA_INTEGRADOR_COMPLETO.md](evidencias/docs/AUDITORIA_INTEGRADOR_COMPLETO.md) · Pendientes: [PENDIENTES.md](PENDIENTES.md)

Estado al cierre de la Etapa 5 (21 de noviembre de 2026), rama `feat/integrador-etapa5-entrega-parte1`. La parte móvil se actualizó el 24 de noviembre de 2026 con un teléfono físico (Samsung Galaxy A56) y la app Eco Boceto 1.3. La fuente es la guía vigente del docente (`Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf`).

## Categorías

| Etiqueta | Significado |
|---|---|
| **VERIFICADO** | Ejecución real en el escritorio (RTX 3060) o pruebas automáticas que pasan |
| **EMULADOR** | Verificado solo en el emulador de Android 16 x86_64, sin OpenCL. **No es una validación en un teléfono** |
| **TELÉFONO** | Verificado en un teléfono físico: Samsung Galaxy A56 (Android 17), solo en la CPU, el 24 de noviembre de 2026. Lo visual (espejo de la frontal, estelas y orientación) lo verificó el estudiante a simple vista |
| **NO VERIFICABLE** | No se pudo comprobar con los equipos disponibles. Hoy: OpenCL en un móvil, porque en el A56 OpenCV no encontró un runtime OpenCL utilizable |
| **DOCUMENTACIÓN** | Hecho como borrador o guion; falta revisión, publicación, grabación o práctica |
| **NO IMPLEMENTADO** | No existe |

## 1. Rúbrica del proyecto (15 puntos × factor de sustentación)

| Criterio (peso) | Escritorio | Móvil | Evidencia principal | Lo que falta |
|---|---|---|---|---|
| 1. Arquitectura multiplataforma (20 %) | **VERIFICADO**: OpenCV y C++; OpenCL en la RTX; VTK | **EMULADOR** y **TELÉFONO** (CPU): el mismo núcleo C++ por JNI. GPU por OpenCL móvil: **NO VERIFICABLE** | T26–T31, T32–T39, T40–T45; 31/31 pruebas instrumentadas (`resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml`); `resultados/app_eco_boceto/telefono_fisico/` y `telefono_fisico_1.3/` | Un teléfono con OpenCL expuesto a las apps |
| 2. Calidad y diseño del efecto (25 %) | **VERIFICADO**: DoG propio con `filter2D` (tamaño **y peso**), 4 filtros, manipulación de píxeles y eco | **EMULADOR**: salida idéntica al núcleo (T40). **TELÉFONO**: el efecto en vivo con las dos cámaras | `EcoBoceto.cpp`; T17–T25, T45; informe, secciones 7 y 9.6 | Revisión del estudiante |
| 3. Benchmark OpenCL / T-API (25 %) | **VERIFICADO**: Mat y UMat, saturación en vivo, ms en pantalla, tecla `b`, 6,7× a 14,0×, uso de la GPU | **EMULADOR** y **TELÉFONO**: controles, ms, % de CPU y benchmark de la app, solo CPU (A56: 18,45 ms a 640×480). Comparación con OpenCL en el móvil: **NO VERIFICABLE** | `resultados/etapa2/`; `resultados/etapa5/emulador/`; `resultados/app_eco_boceto/telefono_fisico/benchmark_20261124_190021/` | Comparación CPU/OpenCL en un teléfono con OpenCL |
| 4. Integración 3D con VTK (30 %) | **VERIFICADO**: plano y prisma texturizados que giran; pinhole verificado (≤ 2,5 px); 72 FPS con PRIME | **EMULADOR**: original, efecto y pasos intermedios. **TELÉFONO**: Original / Eco Boceto con las dos cámaras | `resultados/etapa3/`; capturas del emulador; capturas de la interfaz 1.2 en el teléfono | Evidencia de los pasos intermedios en el teléfono |

## 2. Rúbrica del informe y video-blog (5 puntos)

| Criterio (peso) | Estado | Dónde |
|---|---|---|
| Descripción: introducción, problema, propuesta, conclusiones, bibliografía (35 %) | **DOCUMENTACIÓN**: borrador completo; faltan autores, la revisión del estudiante y la publicación | [INFORME_PARTE_I.md](INFORME_PARTE_I.md) |
| Resultados y gráficas: FPS GPU vs CPU, memoria en los dos modos, explicación matemática (25 %) | Escritorio **VERIFICADO** e incluido en el informe. Móvil: **EMULADOR** y **TELÉFONO** (CPU), en la sección 9.6; GPU en el móvil **NO VERIFICABLE** | Informe, secciones 7 y 9 |
| Redacción, citas a papers y esquema de la solución (20 %) | **DOCUMENTACIÓN**: 19 referencias (12 con DOI comprobado en Crossref y 7 páginas oficiales o documentos del docente); diagrama de arquitectura en Mermaid (exportarlo como imagen si la plataforma no lo dibuja) | Informe, sección 5 y referencias |
| Video en inglés con guion (20 %) | Guion: **DOCUMENTACIÓN** (inglés y traducción). Grabación: **NO IMPLEMENTADO** | [VIDEO_GUION_EN.md](video/VIDEO_GUION_EN.md), [VIDEO_GUION_ES.md](video/VIDEO_GUION_ES.md) |
| Informe en una herramienta Web 2.0 | **DOCUMENTACIÓN**: estructura lista; plataforma por confirmar con el docente | [WEB20_ESTRUCTURA.md](web20/WEB20_ESTRUCTURA.md) |

## 3. Requisitos del texto de la guía

| # | Requisito | Estado | Evidencia |
|---|---|---|---|
| 1 | Kernel propio que detecte bordes y efecto artístico tipo *Sketch* | **VERIFICADO** | DoG (`EcoBoceto.cpp:80–94`); T21 |
| 2 | Pipeline CPU (`Mat`) y T-API (`UMat` + `setUseOpenCL(true)`) | Escritorio **VERIFICADO**; móvil **EMULADOR** y **TELÉFONO** con la CPU; OpenCL móvil **NO VERIFICABLE** | T26–T31, T42 |
| 3 | App de escritorio en C++ con OpenCV | **VERIFICADO** | 45 de 45 pruebas |
| 4 | App móvil con JNI y C++ nativo | **EMULADOR**; **TELÉFONO** (Galaxy A56) | `android/`; 31/31 instrumentadas; registros del teléfono |
| 5 | Demostrar en vivo el consumo de la GPU | **VERIFICADO** con evidencia; ensayo **DOCUMENTACIÓN** | `nvidia_smi_monitor.csv`; [GUIA_DEMOSTRACION.md](GUIA_DEMOSTRACION.md) |
| 6 | Aumentar el kernel en tiempo real para saturar | **VERIFICADO** (escritorio); **EMULADOR** (móvil) | Kernel DoG 3–31; bilateral 0–25 |
| 7 | Controles del **tamaño y peso** de los kernels | **VERIFICADO** (Etapa 5: peso g del DoG) | T45; barrita «Peso DoG»; deslizador en Android |
| 8 | Comparación en pantalla de ms CPU vs OpenCL | **VERIFICADO** (tecla `b`); móvil **EMULADOR** y **TELÉFONO**, solo CPU; OpenCL móvil **NO VERIFICABLE** | `Principal.cpp:732`; botón de benchmark |
| 9 | 4 filtros + el diseñado | **VERIFICADO** | CLAHE, mediana, bilateral, dilatación + DoG |
| 10 | ms, RAM y recursos del sistema en las dos plataformas | Escritorio **VERIFICADO**. Android **EMULADOR**: ms, RAM, estado térmico y **% de CPU** (Etapa 5). **TELÉFONO**: ms, RAM, % de CPU y estado térmico (registros de la 1.2 y la 1.3) | `resultados/etapa5/emulador/01_estelas_cpu.png`; `resultados/app_eco_boceto/telefono_fisico/registro_20261124_185633.csv` |
| 11 | Filtro propio, distinto al de otros grupos | **VERIFICADO**; sustentación **DOCUMENTACIÓN** | Banco de preguntas, H1 |
| 12 | Textura en `cv::viz` sobre una primitiva 3D | **VERIFICADO** | T32–T39; `vista3d_prisma_pantalla.mp4` |
| 13 | Diagrama de la solución, como la figura 4 | **DOCUMENTACIÓN** | Informe, figura 1 |
| 14 | Técnicas contra el ruido de iluminación | **VERIFICADO** | CLAHE, mediana, bilateral, umbral, morfología |
| 15 | Gráfica del efecto por manipulación de píxeles | **VERIFICADO** | Rampa del trazo, papel y suma del eco |
| 16 | Citar el código de terceros y el generado por LLMs | **DOCUMENTACIÓN**: declaración en el informe (sección 14 y anexo C); faltan los aportes del estudiante | `DECLARACION_USO_IA.md` |
| 17 | Funcionando en vivo en la semana de revisión del interciclo | **DOCUMENTACIÓN** (guía lista); **TELÉFONO**: la app funciona en vivo en el Galaxy A56; falta la webcam del escritorio; fecha sin confirmar | [GUIA_DEMOSTRACION.md](GUIA_DEMOSTRACION.md) |
| 18 | Informe Web 2.0 y video-blog en inglés | **DOCUMENTACIÓN**; grabación **NO IMPLEMENTADO** | `docs/entrega/` |
| 19 | En el móvil: original, efecto final y pasos intermedios | **EMULADOR**; **TELÉFONO**: Original / Eco Boceto con las dos cámaras | Capturas 02 y 03 del emulador; `resultados/app_eco_boceto/telefono_fisico/README.md` |

## 4. Sustentación

| Elemento | Estado |
|---|---|
| Banco de 54 preguntas con respuestas enlazadas a archivo y línea | **DOCUMENTACIÓN**: listo; falta la práctica del estudiante |
| Guía de demostración con comandos y plan B | **DOCUMENTACIÓN**: lista; falta ensayarla con cámara y teléfono |
| Respuesta personal sobre el uso de IA (H4) | **NO IMPLEMENTADO**: la redacta el estudiante |
