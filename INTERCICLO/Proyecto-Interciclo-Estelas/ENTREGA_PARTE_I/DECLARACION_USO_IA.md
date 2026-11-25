# Declaración de uso de inteligencia artificial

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
