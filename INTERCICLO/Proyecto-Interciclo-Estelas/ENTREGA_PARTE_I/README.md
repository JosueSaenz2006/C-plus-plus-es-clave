# Proyecto Integrador, Parte I — paquete de revisión (no entregado)

Filtro de estelas temporal con boceto DoG (C++17 / OpenCV), CPU/OpenCL, renderizado VTK y aplicación Android con JNI.

**ESTADO:** software y documentación preparados para revisión; **NO PUBLICADO NI ENTREGADO**.
Los resultados del teléfono físico (Samsung Galaxy A56, solo CPU: OpenCV no encontró allí un runtime OpenCL utilizable) van separados de los del emulador; la webcam y los controles manuales de la versión final siguen pendientes.
Hay marcadores [COMPLETAR] y [POR CONFIRMAR] que deben conservarse hasta tener datos ciertos.

## Abrir en este orden
1. INFORME_PARTE_I.md — informe académico editable, ecuaciones, resultados y declaración IA.
2. INDICE_EVIDENCIAS.md — origen exacto de figuras y registros.
3. GUIA_INSTALACION.md y codigo/ — código fuente y recompilación portable.
4. GUIA_DEMOSTRACION.md y SIMULACRO_SUSTENTACION.md — preparación práctica.
5. video/VIDEO_GUION_EN.md y video/STORYBOARD_EN.md — producción del video (todavía sin grabación final).
6. web20/PLAN_PUBLICACION.md, web20/WEB20_ESTRUCTURA.md y web20/paginas/ — páginas listas para importar (importar_notion.zip, sin versionar); nada publicado.
7. bibliografia/REFERENCIAS.md, bibliografia/VERIFICACION_REFERENCIAS.md, bibliografia/referencias.bib y DECLARACION_USO_IA.md.
8. REVISION_FINAL_PARTE_I.md, PENDIENTES.md y MATRIZ_CUMPLIMIENTO_PARTE_I.md.

Las APK son de depuración y se guardan en apk/: app-arm64-v8a-debug.apk para un teléfono (Eco Boceto 1.2 y 1.3 se probaron en un Samsung Galaxy A56; INFORME_PARTE_I.md, sección 9.6) y app-x86_64-debug.apk **solo para el emulador**. Ese directorio está ignorado para no versionar binarios grandes.
No se incluyen los SDK, el entorno Python, el video original de terceros, ni datos privados del estudiante.
