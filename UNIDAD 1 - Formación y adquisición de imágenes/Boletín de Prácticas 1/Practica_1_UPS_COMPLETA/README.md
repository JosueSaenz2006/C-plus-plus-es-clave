# Práctica 1 · Entropía y perturbaciones en imágenes digitales (UPS)

**Entrega para AVAC:** `Practica_1_Entropia_UPS.pdf`. Contiene la portada UPS y el cuaderno completo, con su código y sus resultados.

## Contenido

- `Practica_1_Entropia_UPS.ipynb`: cuaderno ejecutado desde un kernel limpio.
- `preparar_datos.py`: selección reproducible y descarga de las 3000 imágenes.
- `datos/manifiesto.csv` y `datos/procedencia.json`: procedencia de los datos.
  - El manifiesto registra clase, archivo, SHA-256, URL y estado de cada imagen examinada.
  - La procedencia registra revisión, semilla, licencia y atribución.
  - Las fotografías (`datos/<clase>/`) no se publican; `.gitignore` las excluye.
- `resultados/`:
  - `entropias.csv`: 12 000 filas, una por imagen y estado;
  - `resumen.csv`: estadísticas por espacio de color, clase y estado;
  - las dos gráficas estadísticas.
- `informe/`: proyecto LaTeX (IEEEtran, portada UPS) y `exportar_cuaderno.py`, que convierte el cuaderno en el cuerpo del PDF.
- `requirements.txt`: versiones utilizadas.

## Decisiones técnicas

- **Datos:** Intel Image Classification, clases forest, sea y street, partición `seg_train`.
  - Se toman 1000 imágenes por clase en orden aleatorio con semilla 2026.
  - Solo se aceptan imágenes legibles, RGB de 150×150 y con SHA-256 no repetido.
  - Las URL apuntan a una revisión fija de la copia de Hugging Face.
  - El conjunto es público, así que su exclusividad frente a otros estudiantes no puede comprobarse.
- **Perturbaciones:** una función, `perturbar`, con un generador `default_rng([2026, i])` por imagen.
  - Leve: ruido gaussiano σ = 0.05.
  - Moderada: Cutout negro de 50×50.
  - Alta: copia de una región de 60×60 en otra posición, sin solaparse.
  - Las 9000 versiones modificadas no se guardan; se regeneran al vuelo.
- **Entropía:** media del mapa `rank.entropy` con `disk(5)`, en bits.
  - RGB: entropía media por canal, es decir, la media de los tres mapas; no es la entropía conjunta.
  - Gris: el mapa de `rgb2gray`.
- **Paralelismo:** hilos (`ThreadPoolExecutor`), porque `rank.entropy` libera el GIL. El cuaderno comprueba en 30 imágenes que los resultados con hilos y en serie son idénticos.

## Reproducción

```bash
python -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/python preparar_datos.py
.venv/bin/jupyter execute --inplace Practica_1_Entropia_UPS.ipynb
```

`preparar_datos.py` solo hace falta si no existe `datos/`. Para regenerar el PDF:

```bash
python informe/exportar_cuaderno.py
cd informe && tectonic main.tex
```

## Registro de pruebas

Todas las cifras proceden de ejecuciones reales del 4 de noviembre de 2026 (Python 3.12.14, NumPy 2.5.4, scikit-image 0.26.0, pandas 3.1.1).

| Prueba | Resultado |
|---|---|
| Descarga y selección (`preparar_datos.py`) | 279 s. Se examinaron 3010 imágenes y se seleccionaron 3000; se descartaron 10 (7 de otro tamaño y 3 duplicados exactos). Revisión `9746c77` |
| Integridad de los datos | 3000 archivos legibles, RGB 150×150, con SHA-256 únicos e iguales a los del manifiesto |
| Subconjunto de 10 imágenes por clase | Serie 8.7 s; hilos 1.8 s (×4.8). Resultados idénticos (`assert`) |
| Lote completo | 3000 imágenes × 4 estados en 188 s; el cuaderno completo, en 209 s, desde un kernel limpio |
| Determinismo | Dos ejecuciones limpias independientes producen salidas idénticas, salvo los tiempos |
| Validaciones del cuaderno | 12 000 filas. Las 9000 versiones modificadas difieren de su original. Las entropías son finitas y están en [2.376, 5.900] bits, con un máximo teórico de 6.340. Existen las dos gráficas estadísticas |
| PDF | 15 páginas A4, sin cajas desbordadas. Contiene 12/12 entradas, 190/190 líneas de código, 52/52 líneas de salida y 1702/1702 palabras de texto. Las 4 figuras son idénticas píxel a píxel a las del cuaderno |

Correspondencia con la rúbrica de la guía:

1. **Fundamentación y originalidad:** secciones 2 y 3 del cuaderno. Las 3 clases × 1000 imágenes se verifican con SHA-256; la procedencia y el riesgo de coincidencia quedan documentados.
2. **Automatización del pipeline:** `perturbar` y `procesar` se aplican a las 3000 imágenes y las 9000 versiones modificadas se verifican.
3. **Procesamiento y espacios de color:** `rank.entropy` por canal RGB (media por canal) y en gris.
4. **Diagramas de cajas y bigotes:** sección 6.1, original frente a las tres modificaciones, en RGB y gris, por clase y en total.
5. **Discusión estadística:** perfiles de las 1000 imágenes de cada clase (6.2), tabla numérica (6.3), cuantificación de los mecanismos (6.4) y discusión (7).

## Licencia y atribución

Las imágenes de Intel Image Classification fueron publicadas por Intel en Analytics Vidhya (DataHack). Las distribuye en Kaggle el usuario puneet6060 y se descargaron de la copia de Hugging Face `sfarrukhm/intel-image-classification`. Su licencia no es abierta: se usan con fines académicos y no se redistribuyen. El PDF y el cuaderno incluyen solo 12 ejemplos en una figura.
