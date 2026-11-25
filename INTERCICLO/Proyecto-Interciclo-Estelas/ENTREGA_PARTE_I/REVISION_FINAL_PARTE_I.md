# Revisión final de la Parte I (Etapa 6, 21 de noviembre de 2026)

> Fuentes: [README.md](README.md) · Informe: [INFORME_PARTE_I.md](INFORME_PARTE_I.md) · Simulacro: [SIMULACRO_SUSTENTACION.md](SIMULACRO_SUSTENTACION.md)

> **Nota del 24 de noviembre de 2026:** después de esta revisión, la app Eco Boceto 1.2 y 1.3 se probó en un teléfono físico, un Samsung Galaxy A56, solo en la CPU: OpenCV no encontró allí un runtime OpenCL utilizable. Resultados en el informe (sección 9.6), en [APP_ECO_BOCETO.md](evidencias/docs/APP_ECO_BOCETO.md) (sección 14) y en [`telefono_fisico/README.md`](evidencias/resultados/app_eco_boceto/telefono_fisico/README.md) y [`telefono_fisico_1.3/README.md`](evidencias/resultados/app_eco_boceto/telefono_fisico_1.3/README.md). Este documento conserva el estado del 21 de noviembre; la matriz vigente es [MATRIZ_CUMPLIMIENTO_PARTE_I.md](MATRIZ_CUMPLIMIENTO_PARTE_I.md).

**Estado general.**
- Paquete listo para la revisión del estudiante.
- **No publicado, no subido a AVAC y sin commit de la Etapa 6** (rama `feat/integrador-etapa6-cierre-parte1`; la Etapa 5 es el commit `e846040`).
- No se desarrolló la Parte II.

**Dos hechos de esta etapa que el estudiante debe conocer.**
- El 21/11 a las 17:39 la carpeta del proyecto se movió de `UNIDAD1/EJEMPLOS-CODIGO/` a `VISION-MATERIAL/EJEMPLOS-CODIGO/`. Git quedó íntegro y una compilación limpia en la ruta nueva pasa 45/45.
- El generador `docs/preparar_paquete_parte1.py` y una primera versión del paquete aparecieron a las 18:35 sin pasar por esta sesión. Se revisaron y se corrigieron: dejaba figuras duplicadas, ponía pies genéricos y traía un simulacro sin código. Ahora es la forma oficial de rehacer `ENTREGA_PARTE_I/`.

## 1. Estado de cada requisito de la guía

**Categorías:**
- **VERIFICADO:** ejecución real en el escritorio o pruebas que pasan.
- **EMULADOR:** solo en el emulador de Android 16 x86_64, que no tiene OpenCL.
- **TELÉFONO:** pendiente de un teléfono físico.
- **DOCUMENTACIÓN:** listo como texto; falta la acción del estudiante.

| Requisito | Estado | Evidencia |
|---|---|---|
| Kernel propio que detecta bordes, más efecto *Sketch* | VERIFICADO | `EcoBoceto.cpp:80-94`; T21; informe §7.3 |
| Cuatro filtros de clase y controles de tamaño **y peso** | VERIFICADO | T22, T45; barritas `Kernel DoG` y `Peso DoG` |
| Efecto dibujado por manipulación de píxeles | VERIFICADO | Rampa del trazo, papel y suma del eco (§7.4, §7.1) |
| Pipeline `Mat` y `UMat` con OpenCL | Escritorio VERIFICADO; EMULADOR sin OpenCL; TELÉFONO | T26–T31, T42; `benchmark.md` |
| Saturación en vivo y ms CPU frente a OpenCL en pantalla | VERIFICADO (escritorio); EMULADOR (solo CPU) | Tecla `b`; tabla 5 del informe |
| Consumo de la GPU demostrable en vivo | VERIFICADO con evidencia; ensayo pendiente | `nvidia_smi_monitor.csv`; guía de demostración |
| ms, RAM y recursos en las dos plataformas | Escritorio VERIFICADO; EMULADOR | Tablas 6 y 8; figura 13 |
| Textura dinámica en `cv::viz` sobre primitivas 3D | VERIFICADO | T32–T39; `vista3d_prisma_pantalla.mp4` |
| App Android con JNI y C++; original, efecto y pasos intermedios | EMULADOR (11/11 pruebas); TELÉFONO | `android/`; figuras 12 y 13 |
| Diagrama de la solución | VERIFICADO (figura 1 en PNG) | `docs/diagrama_arquitectura.py` |
| Citas de código de terceros y del LLM | DOCUMENTACIÓN; faltan los aportes del estudiante | Informe §14, anexo C y `DECLARACION_USO_IA.md` |
| Informe en Web 2.0 | DOCUMENTACIÓN; plataforma sin aprobar | `web20/` |
| Video-blog en inglés | Guion y storyboard: DOCUMENTACIÓN. **Video: no existe** | `video/` |
| Funcionando en vivo en la semana de revisión | DOCUMENTACIÓN; webcam y teléfono pendientes; fecha sin confirmar | `GUIA_DEMOSTRACION.md` |

## 2. Evidencia verificable

**Resultados del escritorio:**
- benchmark: `resultados/etapa2/benchmark/benchmark.md`, con repetición;
- memoria: `resultados/etapa2/app_cpu_vs_opencl.txt`;
- GPU: `resultados/etapa2/nvidia_smi_monitor.csv` y `kernels_opencl_compilados.txt`.

**VTK:** `resultados/etapa3/app_pantalla.txt`, capturas y videos de la pantalla real.

**Android, solo emulador:** `resultados/etapa4/emulador/` y `resultados/etapa5/emulador/` (registros CSV, capturas, XML de las pruebas instrumentadas).

**Pruebas:**
- `resultados/ctest.txt`, `resultados/salida_pruebas.txt` y `resultados/reporte_pruebas.md`;
- en el paquete, `evidencias/`;
- procedencia de cada figura: `INDICE_EVIDENCIAS.md`, con el rótulo EMULADOR en las capturas de Android.

**Referencias:** `bibliografia/VERIFICACION_REFERENCIAS.md` (Crossref y HTTP, una por una) y `bibliografia/referencias.bib`.

## 3. Defectos encontrados y corregidos en la Etapa 6

**Referencias:**
1. **[19] tenía un título incorrecto.** Se citaba con el nombre del archivo, «Tutorial OpenCL Parallel Computing con OpenCV v1.0». El título interno es «Visión por computador en Android con OpenCV y OpenCL: guía práctica de desarrollo con C++ y Python», versión 1.1.
2. **[18] tenía el título incompleto.** Se copió del encabezado de la guía.
3. **[18] y [19] no se citaban en el texto.** Ahora se citan en §1 y §4.
4. **[5] no era pertinente para la T-API.** El artículo es de 2012 y la T-API llegó con OpenCV 3.0. Ahora se cita para OpenCV en tiempo real.
5. **Datos faltantes:** a [1] le faltaba el lugar y a [9] el editor. Se confirmó la 2.ª edición de [6] y de [7].

**Afirmaciones técnicas corregidas contra el código y los datos:**
6. **Costo de k.** «La convolución directa es O(k²); k es el control principal para saturar» era falso en la CPU. OpenCV 4.14 usa la DFT con k ≥ 9 (`filter.dispatch.cpp:1244-1245`, verificado en su código fuente), y la CPU solo pasa de 9,56 a 10,79 ms de k = 11 a 31. Se corrigió en el informe, el banco (A8) y `FUNDAMENTO_TECNICO.md`.
7. **Rango del MAE.** «0,005–0,018» era incorrecto. El rango medido es 0,0097–0,0189 frente a la CPU sin IPP; con IPP y d = 5 llega a 0,52–0,54, por el bilateral de IPP.
8. **Costo del problema.** «60–390 ms a 720p» mezclaba configuraciones. Ahora dice 62,5 ms (la mejor CPU) y 392,8 ms (IPP) con la carga máxima.
9. **Suma cero.** «Respuesta exactamente 0» pasó a «prácticamente nula»: T21 mide $|\sum h| < 10^{-6}$. Además, «99,7 % de la masa» vale por eje; en la ventana cuadrada es 99,5 %.
10. **Benchmark Android.** El p95 era 35,34, no 35,33, y el total a 720p es 58,98, no 58,87.
11. **Medianas del emulador.** Se aclaró que descartan los 3 primeros segundos; así se reproducen exactamente.
12. **Tiempo fuera del código nativo.** Los ~15 ms ya no se atribuyen a pasos que no se midieron por separado.
13. **Dos tipos de FPS.** Se distingue el *FPS de procesamiento* (1000 / media o mediana, según la tabla) del *FPS de presentación* (bucle completo).
14. **RAM de OpenCL.** Los «168 MB del runtime de NVIDIA (bibliotecas y memoria del driver)» decían más de lo medido. Ahora solo se afirma lo medido: activar OpenCL sube la RAM de 127,3 a 321,5 MB.
15. **Generalizaciones.** «Siempre presente» y «en portátiles Optimus» se limitaron a este equipo.

**Atribución:**
16. «Diseñado por el grupo» pasó a «propio del proyecto».
17. «Preparó el banco de preguntas» se corrigió: lo redactó la IA.
18. *Take on Me* es la referencia de la guía, no una idea del estudiante.
19. La declaración de IA ahora incluye el informe, el video, la Web 2.0 y los materiales de sustentación.

**Forma:**
20. Se numeraron 13 figuras y 12 tablas, con unidades, condiciones y fuente.
21. El diagrama Mermaid se reemplazó por una figura PNG generada por script, porque Mermaid no se dibuja en Web 2.0.

**Portabilidad:**
22. Había 10 rutas `/home/<usuario>` en resultados y scripts antiguos. Se reemplazaron sin tocar las mediciones.
23. El Anexo A dependía de `~/aplicaciones/...`; ahora usa `./gradlew` y `local.properties`.

**Paquete:**
24. Ya no hay figuras duplicadas ni pies genéricos.
25. El storyboard se sincronizó con las 7 secciones del guion.
26. El simulacro tiene código exacto y matemática.
27. Los APK tienen SHA-256 y el rótulo «solo emulador» o «sin validar en un teléfono».

## 4. Pendientes que requieren al usuario

Para ver todas las marcas: `grep -rn '\[COMPLETAR\|\[POR CONFIRMAR\|\[PENDIENTE' docs/entrega`. No se llenó ninguna con suposiciones.

**Datos que solo el estudiante puede escribir:**
1. Nombres de los autores del informe.
2. Aportes personales: qué revisó línea por línea, qué ejecutó y qué modificó o rechazó.
3. Otras herramientas de IA usadas.
4. Confirmación de la declaración de responsabilidad.
5. Respuesta personal a la pregunta 11 del simulacro.

**Confirmaciones del docente:**
6. Número de grupo.
7. Fecha de la sustentación.
8. Contenido exacto de la entrega en AVAC.
9. Plataforma Web 2.0 aceptada.
10. Si el informe y el video valen 4 o 5 puntos.

**Acciones:**
11. Grabar y montar el video siguiendo `video/STORYBOARD_EN.md`.
12. Probar con una webcam.
13. Instalar el APK arm64 en un teléfono y medir. Si el teléfono no expone OpenCL, registrarlo así.
14. Publicar en la Web 2.0 solo con autorización.
15. Autorizar el commit de la Etapa 6.

## 5. Estructura final del paquete `ENTREGA_PARTE_I/`

Se genera con `python3 docs/preparar_paquete_parte1.py`. Cada ejecución rehace `figuras/`, `evidencias/`, `codigo/` y `video/evidencias/`.

```
README.md, GUIA_INSTALACION.md, INDICE_EVIDENCIAS.md, REVISION_ENLACES.txt
INFORME_PARTE_I.md, DECLARACION_USO_IA.md
bibliografia/   REFERENCIAS.md, VERIFICACION_REFERENCIAS.md, referencias.bib
figuras/        30 imágenes con el nombre de su origen (la numeración la lleva el informe)
codigo/         C++17, CMake portable, pruebas y proyecto Android (sin local.properties)
evidencias/     registros, CSV y documentos técnicos de las etapas
video/          VIDEO_GUION_EN.md, VIDEO_GUION_ES.md, STORYBOARD_EN.md y evidencias/ (clips existentes)
web20/          WEB20_ESTRUCTURA.md (páginas y plataforma) y PLAN_PUBLICACION.md
apk/            app-arm64-v8a-debug.apk (teléfono, sin validar), app-x86_64-debug.apk (solo emulador), README con SHA-256
GUIA_DEMOSTRACION.md, BANCO_PREGUNTAS_SUSTENTACION.md, SIMULACRO_SUSTENTACION.md, MATRIZ, PENDIENTES, esta revisión
```

**Sobre los APK:** git los ignora (`ENTREGA_PARTE_I/.gitignore`); el resto del paquete pesa unos 9 MB.

## 6. Resultados de las pruebas (Etapa 6)

| Prueba | Resultado |
|---|---|
| Escritorio, compilación limpia en la ruta nueva (OpenCV 4.14) | **45/45**, 0 avisos, 126,5 s |
| Copia portable `ENTREGA_PARTE_I/codigo/` (OpenCV 5.0.0 del sistema) | **45/45**, 0 avisos, 137,7 s |
| Instrumentadas en el emulador de Android 16 (antes de mover la carpeta) | **11/11** (ProcesadorTest 9, CicloDeVidaTest 2) |
| Enlaces locales del paquete | 0 rotos en cada regeneración; el número exacto está en `ENTREGA_PARTE_I/REVISION_ENLACES.txt` (236 al cerrar la Etapa 6; luego se sumaron las páginas Web 2.0 y la documentación de la app Eco Boceto) |
| Referencias | 12 DOI resueltos en Crossref con metadatos coincidentes; 6 URL con HTTP 200 y título correcto; 2 documentos del docente cotejados con su texto |
| Privacidad | 0 rutas `/home/<usuario>` en archivos versionados; sin correos ni credenciales |

**No se repitieron en la Etapa 6:** ASan + UBSan y la compilación con OpenCV 4.14 desde la copia. Son de la Etapa 5, y en esta etapa no cambió código C++ ni Java.

## 7. Riesgos de entrega y de defensa, y plan de contingencia

| Riesgo | Impacto | Mitigación |
|---|---|---|
| No hay teléfono físico | Móvil sin validar; criterio 1 incompleto | Conseguir uno antes de la fecha. Si no, mostrar el emulador **rotulado** y decirlo así |
| No hay webcam (`/dev/video*` no existe) | No hay demostración en vivo con cámara | Usar videos de archivo (`vtest.avi`) y decirlo; conseguir una webcam USB |
| El video final no existe | 20 % de la nota del informe | Grabar con el storyboard; unas 2 h |
| Web 2.0 sin publicar y sin plataforma aprobada | Requisito de la guía | Preguntar al docente y luego importar el informe (unos 60–90 min) |
| Preguntas de autoría por el uso intensivo de IA | Factor individual | Declaración honesta (§14) y practicar el simulacro |
| Demostración con la Intel dibujando | Parecería que OpenCL no acelera (25 FPS) | Lanzar con PRIME (comandos en la guía de demostración) |
| Explicar mal el costo de k | Pregunta técnica fallida | Simulacro, pregunta 4 (DFT en la CPU) |

**Plan de contingencia.** Cada alternativa se presenta con su etiqueta; ninguna equivale a una prueba física:
1. **Sin webcam:** la app de escritorio con un video de archivo como entrada, junto con `nvidia-smi` en vivo. Ese sí es un hardware real: la RTX 3060.
2. **Sin teléfono:** el emulador «Android 16 x86_64, sin OpenCL» y las 11 pruebas instrumentadas. Se dice que no hay mediciones móviles.
3. **Si falla la app en vivo:** los clips existentes (`vista3d_prisma_pantalla.mp4`, `etapa1_demo_eco.mp4`) y las gráficas del benchmark, identificados como grabaciones previas.

## 8. Recomendación

**El contenido técnico es defendible** y cada cifra tiene una fuente verificada. Las referencias están revisadas, el código compila y pasa sus pruebas desde una copia portable, y las limitaciones se declaran.

**Todavía no es seguro presentarlo tal cual.** Antes hay que:
- llenar los datos del §4 (autores, aportes personales y responsabilidad);
- grabar el video;
- publicar la Web 2.0 aprobada por el docente;
- practicar el simulacro.

**Si no se consigue un teléfono antes de la fecha:** presentar la parte móvil como validada solo en el emulador. No hacen falta más funcionalidades para la Parte I.
