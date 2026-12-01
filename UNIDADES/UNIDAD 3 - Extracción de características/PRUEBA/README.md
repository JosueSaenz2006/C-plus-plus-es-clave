# Evaluaciones prácticas de las Unidades 1 y 2

> Volver a la [Unidad 3](../unidad3.md). Están dentro de la Unidad 3 porque se rindieron durante esa unidad, pero solo usan contenidos de U1 y U2.

## `ejemplo-vladi/`: «imágenes intercaladas»

- `archivos/`: enunciado (PDF) e imágenes `practica_*` de la evaluación.
- `codigo/`: solución en C++.
  - `Principal.cpp` y `prueba.cpp` (separan dos imágenes mezcladas píxel a píxel y las dejan legibles);
  - `INFORME.md`, `GUIA-EXAMEN.md`, `CMakeLists.txt` y `resultados/`.

## `prueba-josue/`: Fila A, «Los canales alterados» (1 de diciembre de 2026)

**Enunciado y programa:**
- `ARCHIVOS/`: enunciado, LEEME con las preguntas de defensa e imagen alterada propia.
- `Principal.cpp` y `Makefile` (`make run`): el programa deshace la operación de cada canal (inversión con ruido impulsivo, rotación de bits y compresión del rango) y los reordena a B, G, R.

**Resultados y documentos:**
- Evidencias: `histograma_0/1/2.png`, `rotaciones.png`, `ordenes.png`, `restaurada.png` y `resultados.txt`.
- Documentos: `BITACORA_HIPOTESIS.md`, `EXPLICACION_MATEMATICA.md`, `DEFENSA_ESCRITA.md` y `CONSULTAS_IA.md` (registro de uso de IA).
- `CODIGO/`: versión final del código, sus evidencias y el informe en PDF y ODT.

**Primera versión:** `version_preliminar1.cpp`, `CONTEXTO_RESOLUCION.md`, `diagnostico_temporal.py` y las imágenes `canal_*`, `rotacion_4/5`, `hipotesis_orden_012`, `rojo_corregido`, `verde_expandido` y `comparacion_ordenes`.
