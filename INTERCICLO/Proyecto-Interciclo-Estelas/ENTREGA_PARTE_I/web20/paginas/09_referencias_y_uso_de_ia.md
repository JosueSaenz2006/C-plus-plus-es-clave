# Referencias y uso de IA

## 14. Declaración de uso de inteligencia artificial

- **Herramienta:** se usó **Claude Code (Anthropic)**, un agente de programación con el modelo **Claude Opus 5.5**, en sesiones dirigidas por el estudiante durante las Etapas 1 a 6 (21 de noviembre de 2026) y en la app Eco Boceto 1.2 y 1.3 (24 de noviembre de 2026), y **Antigravity** para el cierre documental de la 1.3. El trabajo de interciclo (modo siluetas, 5 de noviembre) también tuvo asistencia de IA. Su conversación está respaldada en `INTERCICLO/RESPALDO-CHAT-2026-11-05/`, fuera de git por contener datos personales. **[COMPLETAR: otras herramientas usadas por el estudiante, por ejemplo para resumir el material del curso]**
- **Qué recibió asistencia:** prácticamente todo el código C++ y Java, los archivos CMake y Gradle, las pruebas automáticas, los scripts de gráficas y la documentación técnica. También la redacción de este informe, la búsqueda y verificación de las referencias, el guion y el storyboard del video, la página Web 2.0, la guía de demostración, el banco de preguntas y el simulacro de sustentación. La asistencia queda declarada en esta sección, en el anexo C y en `DECLARACION_USO_IA.md`. Los commits de cada etapa son:

  *Tabla 11. Commits de cada etapa.*

  | Etapa | Commit |
  |---|---|
  | 1 | `7d52b3e` |
  | 2 | `89326a3` |
  | 3 | `40d8008` |
  | 4 | `4ea4a13` |
  | 5 | `e846040` |
  | 6 | `29eef56` |
  | Producción del video y Web 2.0 | `649b0bb` |
  | App Eco Boceto 1.2 | `710e451` y `6891b12` |
  | Actualización documental de hashes e IA | `c1fec53` |
  | App Eco Boceto 1.3 (cambio de cámara) | `9287bc4` (`feat/eco-boceto-camera-switch`) |
- **Eco Boceto 1.3 (24 de noviembre de 2026): aportación propia asistida por IA.**
  - **Qué es:** el botón de cambio entre la cámara trasera y la frontal, con su ícono y el espejo de la frontal; la recuperación ante fallos de cámara; el ajuste de la barra superior para que el ícono de ajustes no quede cortado; y sus pruebas instrumentadas.
  - **En qué se apoya:** en el patrón del tutorial del docente [19] (`VISION-MATERIAL/MATERIAL DE CLASE/Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf`, título interno «Visión por computador en Android con OpenCV y OpenCL»: `JavaCameraView` con `CvCameraViewListener2`), que no incluye cambio de cámara, y en la interfaz de OpenCV 4.14 (`setCameraIndex`, `CAMERA_ID_FRONT` y `CAMERA_ID_BACK`). La carpeta completa de código del docente no estaba disponible.
  - No se añadieron dependencias ni código externo.
  - Los metadatos de los commits muestran solo al estudiante; aun así, esta asistencia de IA queda declarada aquí.
- **Cierre experimental:** Codex asistió en el diagnóstico, la compilación Android con OpenCL, la instrumentación y la documentación. El estudiante verificó y aprobó los resultados antes del cierre.
- **Qué se validó con pruebas:**
  - 45/45 pruebas de escritorio con OpenCV 4.14 y 5.0;
  - ASan + UBSan;
  - pruebas instrumentadas en Android, en el emulador: 11/11 hasta la Etapa 6, 17/17 y 22/22 en la 1.2, 27/27 en la 1.3 inicial y 31/31 en la 1.3 final, con cámara trasera y frontal;
  - dos corridas del benchmark;
  - mediciones en la pantalla real;
  - mediciones históricas en CPU (1.2, 1.3 inicial y 1.3 final), y mediciones CPU/OpenCL de la variante experimental (§9.8).

  Ninguna cifra de este informe sale de la IA sin una ejecución que la respalde. Las del teléfono salen de los registros y del benchmark de la propia app en el Galaxy A56. Las comprobaciones visuales del teléfono (espejo, estelas, orientación e ícono de ajustes en la 1.3 previa a las últimas correcciones) las hizo el estudiante a simple vista y se declaran como tales.
- **Aportes y decisiones del estudiante que constan en las sesiones:**
  - la idea del eco temporal, inspirada en el video de Fernanfloo (la referencia *Take on Me* es de la guía [18]);
  - las restricciones de trabajo: no inventar resultados, no modificar el código del docente, no actualizar drivers, CUDA ni OpenCV;
  - la aprobación de cada etapa tras revisar sus resultados;
  - la elección de herramientas (Android Studio, SDK y emulador) y la autorización de cada instalación;
  - la exigencia de separar escritorio, emulador y teléfono;
  - la prueba en el teléfono físico del 24 de noviembre de 2026: dio el permiso de cámara y verificó a simple vista el espejo de la frontal, las estelas con las dos cámaras, la orientación vertical y horizontal, y la visibilidad y funcionamiento del ícono de ajustes (en la 1.3 previa a las últimas correcciones).

  **[COMPLETAR por el estudiante: qué partes revisó línea por línea, qué ejecutó personalmente, qué modificó o rechazó.]**
- **Prompts:** el anexo C resume las instrucciones de cada etapa. Las transcripciones completas se guardan localmente y pueden entregarse al docente si las solicita.
- **Responsabilidad [POR CONFIRMAR por el estudiante]:** el estudiante declara que comprende la lógica matemática y el funcionamiento del código presentado, y que lo sustentará en la defensa oral. El banco de preguntas (`docs/entrega/BANCO_PREGUNTAS_SUSTENTACION.md`) y el simulacro (`docs/entrega/SIMULACRO_SUSTENTACION.md`) los redactó la herramienta de IA a partir del código; el estudiante los usa para prepararse.

## Referencias

Formato IEEE. Cada DOI se comprobó en Crossref y cada URL respondió el 21 de noviembre de 2026; el detalle está en `ENTREGA_PARTE_I/bibliografia/VERIFICACION_REFERENCIAS.md` y el BibTeX en `ENTREGA_PARTE_I/bibliografia/referencias.bib`.

[1] C. Tomasi and R. Manduchi, "Bilateral filtering for gray and color images," in *Proc. 6th Int. Conf. Computer Vision (ICCV)*, Bombay, India, 1998, pp. 839–846, doi: 10.1109/ICCV.1998.710815.

[2] D. Marr and E. Hildreth, "Theory of edge detection," *Proc. R. Soc. Lond. B*, vol. 207, no. 1167, pp. 187–217, 1980, doi: 10.1098/rspb.1980.0020.

[3] H. Winnemöller, J. E. Kyprianidis, and S. C. Olsen, "XDoG: An eXtended difference-of-Gaussians compendium including advanced image stylization," *Computers & Graphics*, vol. 36, no. 6, pp. 740–753, 2012, doi: 10.1016/j.cag.2012.03.004.

[4] J. E. Stone, D. Gohara, and G. Shi, "OpenCL: A parallel programming standard for heterogeneous computing systems," *Computing in Science & Engineering*, vol. 12, no. 3, pp. 66–73, 2010, doi: 10.1109/MCSE.2010.69.

[5] K. Pulli, A. Baksheev, K. Kornyakov, and V. Eruhimov, "Real-time computer vision with OpenCV," *Communications of the ACM*, vol. 55, no. 6, pp. 61–69, 2012, doi: 10.1145/2184319.2184337.

[6] R. Hartley and A. Zisserman, *Multiple View Geometry in Computer Vision*, 2nd ed. Cambridge University Press, 2004, doi: 10.1017/CBO9780511811685.

[7] R. Szeliski, *Computer Vision: Algorithms and Applications*, 2nd ed. Springer, 2022, doi: 10.1007/978-3-030-34372-9.

[8] S. M. Pizer et al., "Adaptive histogram equalization and its variations," *Computer Vision, Graphics, and Image Processing*, vol. 39, no. 3, pp. 355–368, 1987, doi: 10.1016/S0734-189X(87)80186-X.

[9] K. Zuiderveld, "Contrast limited adaptive histogram equalization," in *Graphics Gems IV*, P. S. Heckbert, Ed. Academic Press, 1994, pp. 474–485, doi: 10.1016/B978-0-12-336156-1.50061-6.

[10] T. Huang, G. Yang, and G. Tang, "A fast two-dimensional median filtering algorithm," *IEEE Trans. Acoustics, Speech, and Signal Processing*, vol. 27, no. 1, pp. 13–18, 1979, doi: 10.1109/TASSP.1979.1163188.

[11] R. M. Haralick, S. R. Sternberg, and X. Zhuang, "Image analysis using mathematical morphology," *IEEE Trans. Pattern Analysis and Machine Intelligence*, vol. PAMI-9, no. 4, pp. 532–550, 1987, doi: 10.1109/TPAMI.1987.4767941.

[12] M. D. Hanwell, K. M. Martin, A. Chaudhary, and L. S. Avila, "The Visualization Toolkit (VTK): Rewriting the rendering code for modern graphics cards," *SoftwareX*, vols. 1–2, pp. 9–12, 2015, doi: 10.1016/j.softx.2015.04.001.

[13] Khronos Group, "OpenCL: The open standard for parallel programming of heterogeneous systems." [Online]. Available: https://www.khronos.org/opencl/

[14] OpenCV, "OpenCL support" (core module documentation, 4.x). [Online]. Available: https://docs.opencv.org/4.x/dc/d83/group__core__opencl.html ; and "OpenCL – OpenCV." Available: https://opencv.org/opencl/

[15] OpenCV, "3D Visualizer" (viz module documentation, 4.x). [Online]. Available: https://docs.opencv.org/4.x/d1/d19/group__viz.html

[16] Android Developers, "JNI tips." [Online]. Available: https://developer.android.com/training/articles/perf-jni

[17] Android Developers, "`<uses-native-library>`." [Online]. Available: https://developer.android.com/guide/topics/manifest/uses-native-library-element

[18] V. Robles Bykbaev, "Formato de guía de proyecto integrador. Proyecto Integrador Final - Aceleración Multiplataforma (OpenCL/VTK) y Sistema Distribuido de Traducción de Lengua de Señas mediante Descriptores Morfológicos y Machine Learning," práctica 2-2, Visión Artificial, Carrera de Computación, Universidad Politécnica Salesiana, período octubre 2026 – febrero 2027.

[19] V. Robles Bykbaev (autor indicado como «vlarobbyk»), "Visión por computador en Android con OpenCV y OpenCL: guía práctica de desarrollo con C++ y Python," versión 1.1, material de la asignatura Visión Artificial, Universidad Politécnica Salesiana, 3 de octubre de 2026. Distribuido como `Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf`.

**Nota de uso:**
- las referencias [1] a [3] y [8] a [11] sustentan el diseño del efecto;
- [4], [13] y [14], la T-API y OpenCL; [5], OpenCV en tiempo real;
- [6], [7], [12] y [15], VTK y la geometría;
- [16], [17] y [19], Android;
- [18], los requisitos del proyecto.

## Anexo A. Reproducción

```bash
cmake -S . -B build && cmake --build build -j8 && (cd build && ctest)       # 45 pruebas
./build/vision.bin VIDEO --opencl                                             # app (VIDEO o índice de cámara)
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin VIDEO --opencl   # con la NVIDIA
./build/vision.bin VIDEO --benchmark resultados/etapa2/benchmark             # benchmark (~10 min)
cd android && ./gradlew assembleDebug connectedDebugAndroidTest   # JDK 17+; sdk.dir y opencv.dir en android/local.properties
```

## Anexo B. Documentos técnicos de respaldo

- `docs/FUNDAMENTO_TECNICO.md`: fórmulas y decisiones.
- `docs/ETAPA2_OPENCL.md`: método y tablas completas del benchmark.
- `docs/ETAPA3_VTK.md`: matemática 3D y FPS.
- `docs/ETAPA4_ANDROID.md`: arquitectura JNI y cumplimiento del tutorial.
- `docs/APP_ECO_BOCETO.md`: la app Eco Boceto (interfaz, cambio de cámara de la 1.3 y resultados del teléfono).
- `docs/PRUEBAS.md`: entorno, comandos y resultados.
- `docs/CORRESPONDENCIA_CLASE.md`: qué viene de los ejemplos de clase y qué es extensión.
- `docs/AUDITORIA_INTEGRADOR_COMPLETO.md`: control de requisitos.
- `docs/entrega/REVISION_FINAL_PARTE_I.md`: revisión final de la Etapa 6 y pendientes.
- `ENTREGA_PARTE_I/README.md`: paquete de entrega, generado con `docs/preparar_paquete_parte1.py`.

## Anexo C. Instrucciones (prompts) del estudiante por etapa

Resumen fiel de las instrucciones dadas a la herramienta de IA. Las transcripciones completas se conservan localmente.

*Tabla 12. Instrucciones principales del estudiante por etapa.*

| Fecha | Etapa | Instrucción principal del estudiante |
|---|---|---|
| 5 nov 2026 | Interciclo | Efecto de estelas en video con OpenCV y C++, sin resultados simulados y conservando los ejemplos del docente |
| 21 nov 2026 | Auditoría inicial | «No inventes pruebas, métricas, FPS ni resultados de GPU… Cuando autorice una etapa, explícame primero qué vas a realizar… No quiero que avances por múltiples fases sin mostrarme los resultados intermedios» |
| 21 nov 2026 | Etapa 1 | Eco temporal con boceto: kernel DoG propio y 4 filtros |
| 21 nov 2026 | Etapa 2 | Pipeline dual CPU/OpenCL y benchmarking riguroso; comparación justa; no modificar el código del profesor; no actualizar drivers, CUDA ni OpenCV |
| 21 nov 2026 | Etapa 3 | VTK: plano y prisma con textura dinámica, matemática de la proyección; «no confundas pruebas sintéticas… con una validación visual real» |
| 21 nov 2026 | Etapa 4 | App Android nativa con JNI que reutilice `EcoBoceto`; «no quiero… una recreación del algoritmo en Java/Kotlin»; «no inventes mediciones de un teléfono que todavía no se haya conectado» |
| 21 nov 2026 | Auditoría integral | Matriz de cumplimiento de la guía, análisis de la Parte II y plan de entrega |
| 21 nov 2026 | Etapa 5 | Tres mejoras pequeñas (CPU en Android, peso del kernel DoG, APK arm64), informe, Web 2.0, guion del video en inglés, guía de demostración y banco de preguntas |
| 21 nov 2026 | Etapa 6 | Control de calidad final: auditoría del informe y de las 19 referencias, paquete de entrega, Web 2.0, storyboard, simulacro y riesgos; «No declares verificado lo que no se ha probado físicamente» |
| 24 nov 2026 | Eco Boceto 1.2 y 1.3 | Rediseño de interfaz móvil, validación en Samsung Galaxy A56 por CPU sin suponer OpenCL, cambio entre cámara trasera y frontal con espejo y recuperación ante fallos, corrección de la barra superior y cierre documental del paquete sin inventar grabaciones ni exponer capturas privadas |

