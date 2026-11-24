# Declaración de uso de inteligencia artificial

- **Herramienta:** se usó **Claude Code (Anthropic)**, un agente de programación con el modelo **Claude Opus 5.5**, en sesiones dirigidas por el estudiante durante las Etapas 1 a 6 (21 de noviembre de 2026). El trabajo de interciclo (modo siluetas, 5 de noviembre) también tuvo asistencia de IA. Su conversación está respaldada en `INTERCICLO/RESPALDO-CHAT-2026-11-05/`, fuera de git por contener datos personales. **[COMPLETAR: otras herramientas usadas por el estudiante, por ejemplo para resumir el material del curso]**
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
- **Qué se validó con pruebas:**
  - 45 pruebas de escritorio con OpenCV 4.14 y 5.0;
  - ASan + UBSan;
  - 11 pruebas instrumentadas en Android;
  - dos corridas del benchmark;
  - mediciones en la pantalla real.

  Ninguna cifra de este informe sale de la IA sin una ejecución que la respalde. Los resultados de un teléfono físico **no existen todavía** y no se presentan.
- **Aportes y decisiones del estudiante que constan en las sesiones:**
  - la idea del eco temporal, inspirada en el video de Fernanfloo (la referencia *Take on Me* es de la guía [18]);
  - las restricciones de trabajo: no inventar resultados, no modificar el código del docente, no actualizar drivers, CUDA ni OpenCV;
  - la aprobación de cada etapa tras revisar sus resultados;
  - la elección de herramientas (Android Studio, SDK y emulador) y la autorización de cada instalación;
  - la exigencia de separar escritorio, emulador y teléfono.

  **[COMPLETAR por el estudiante: qué partes revisó línea por línea, qué ejecutó personalmente, qué modificó o rechazó.]**
- **Prompts:** el anexo C resume las instrucciones de cada etapa. Las transcripciones completas se guardan localmente y pueden entregarse al docente si las solicita.
- **Responsabilidad [POR CONFIRMAR por el estudiante]:** el estudiante declara que comprende la lógica matemática y el funcionamiento del código presentado, y que lo sustentará en la defensa oral. El banco de preguntas (`docs/entrega/BANCO_PREGUNTAS_SUSTENTACION.md`) y el simulacro (`docs/entrega/SIMULACRO_SUSTENTACION.md`) los redactó la herramienta de IA a partir del código; el estudiante los usa para prepararse.
