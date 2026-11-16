# Práctica 2 — Unidad 2: Operaciones y Preprocesamiento de Imágenes
**Universidad Politécnica Salesiana — Sede Cuenca**  
**Carrera de Ingeniería Mecatrónica / Computación**  
**Materia:** Visión por Computador  
**Estudiante:** Josué Sáenz Arias  
**Fecha de Entrega:** Viernes 13 de Noviembre de 2026, 23:59  

---

## 1. Resumen Ejecutivo y Estado de Cumplimiento

Esta práctica implementa de forma rigurosa, reproducible y verificada la totalidad de los requerimientos técnicos y analíticos especificados en la guía oficial de la Unidad 2 y su rúbrica de evaluación:

| Criterio Oficial | Código Rúbrica | Componente Implementado | Estado | Evidencia Clave |
| :--- | :--- | :--- | :---: | :--- |
| **1. Segmentación y Álgebra C++** | `ERR_CPP_MASK` | `parte1_cpp/` (C++17 / OpenCV 5) | **PASS** | Suite CTest 11/11 (100%), videos AVI y capturas PNG |
| **2. Ruido y Filtros Espaciales** | `ERR_NOISE_FILTERS` | `parte2_canny/` (Python 3) | **PASS** | 2 ruidos $\times$ 3 filtros $\times$ 2 kernels (24 casos en CSV) |
| **3. Matriz Visual de Canny** | `ERR_CANNY_MATRIX` | `parte2_canny/` (Jupyter) | **PASS** | Cuadrículas exactas de 12 subplots ($3\times 4$) con $T_l=50, T_h=130$ |
| **4. Morfología Médica** | `ERR_MORPHOLOGY` | `parte3_morfologia/` (Python 3) | **PASS** | 3 estudios reales CC $\times$ 3 kernels elípticos, realce en `int32` |
| **5. Discusión Técnica y Rúbrica** | `ERR_ANALYSIS` | `informe/` (LaTeX IEEEtran) | **PASS** | 18 páginas, métricas completas y advertencia diagnóstica |

---

## 2. Estructura del Proyecto

```text
Practica_2_Unidad_2_UPS/
├── Practica_2_Unidad_2_UPS.pdf      # Informe académico final compilado (18 págs.)
├── README.md                        # Esta guía de reproducción
├── checksums_sha256.txt             # Sumas de verificación criptográfica
│
├── parte1_cpp/                      # PARTE 1: Aplicación C++17 / OpenCV 5
│   ├── CMakeLists.txt               # Configuración de compilación con CTest
│   ├── Principal.cpp                # Punto de entrada interactivo y headless
│   ├── Procesamiento.hpp            # Cabecera de algoritmos de visión puros
│   ├── Procesamiento.cpp            # Implementación matricial en CV_32F
│   ├── tests/
│   │   └── Pruebas.cpp              # Suite unitaria con 11 pruebas matemáticas
│   ├── recursos/
│   │   ├── textura.jpg              # Textura sintética de alta resolución
│   │   ├── video_prueba.mp4         # Secuencia de video para CI/CD sin webcam
│   │   └── generar_recursos.py      # Script generador determinista
│   └── resultados_cpp/              # Evidencia sintética pregenerada (videos y PNG)
│
├── parte2_canny/                    # PARTE 2: Ruido, Filtros y Detector Canny
│   ├── Practica_2_Parte2_Canny.ipynb# Cuaderno autocontenido: calcula todo y exporta resultados/
│   ├── ejecutar_canny.py            # Ejecuta el cuaderno sin abrir Jupyter (nbconvert)
│   ├── datos/
│   │   └── San-Basilio.jpg          # Imagen patrón de referencia
│   └── resultados/
│       ├── metricas_canny.csv       # Tabla cuantitativa (24 configuraciones)
│       ├── matriz_12_canny_poisson.png
│       └── matriz_12_canny_uniforme.png
│
├── parte3_morfologia/               # PARTE 3: Morfología en Imágenes Médicas
│   ├── Practica_2_Parte3_Morfologia.ipynb # Cuaderno autocontenido: calcula todo y exporta resultados/
│   ├── ejecutar_morfologia.py       # Ejecuta el cuaderno sin abrir Jupyter (nbconvert)
│   ├── datos/
│   │   ├── radiografia_torax.png    # Radiografía PA (Dr. Häggström, CC0)
│   │   ├── angiografia_coronaria.png# Angiografía (OpenStax, CC BY 3.0)
│   │   ├── tomografia_torax.png     # TC ventana pulmonar (Ptrump16, CC BY-SA 4.0)
│   │   └── procedencia_imagenes_medicas.json # Manifiesto con hashes SHA-256
│   └── resultados/
│       ├── metricas_morfologia.csv  # Contraste RMS, Tenengrad y Otsu
│       └── *.png                    # Comparativas multiescala y binarización
│
└── informe/                         # Fuentes completas en LaTeX (formato UPS)
    ├── main.tex
    ├── packages.sty, title.tex, datos.tex, bib.bib
    ├── Sections/                    # Secciones I a VII del informe
    └── Images/                      # Figuras vectoriales y mapas de bits
```

---

## 3. Instrucciones de Reproducción y Ejecución

### Requisitos del Sistema
- **Compilador C++:** GCC $\ge 11$ (C++17) o Clang equivalente.
- **OpenCV:** Versión 4.5+ o 5.0+ instalada con cabeceras de desarrollo (`libopencv-dev`).
- **Python:** Python 3.10+ con `numpy`, `opencv-python`, `matplotlib`, `pandas`, `scikit-image` y Jupyter (`nbconvert`, `ipykernel`).
- **LaTeX:** Tectonic o TeX Live (XeLaTeX) para la compilación del informe.

---

### Parte 1: Compilación y Ejecución C++

1. **Configurar y compilar:**
   ```bash
   cd parte1_cpp
   mkdir -p build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Release
   make -j$(nproc)
   ```

2. **Ejecutar Suite de Pruebas Unitarias (Autocomprobaciones sin cámara):**
   ```bash
   ctest --output-on-failure
   # O directamente:
   ./pruebas.bin ALL
   ```
   *Verifica matemáticamente:*
   - $\beta=0$ (imagen original exacta, diferencia 0).
   - $\beta=1$ (textura pura, diferencia 0).
   - $\beta=0.5$ (mezcla aritmética exacta al 50%).
   - $\alpha=0$ (canal azul puro B).
   - $\alpha=1$ (canal rojo puro R).
   - $\alpha=0.5$ (promedio exacto $(B+R)/2$).
   - Rango dinámico acotado estrictamente a $[0, 255]$.
   - Manejo de excepciones ante frames nulos, tamaños distintos, $\beta$ fuera de $[0,1]$ y $\alpha > 1$.
   - Máscara $\beta$ con rampa suavizada en el borde y lienzo docente con cada vista en su celda.
   - Segmentación HSV: prenda azul, rojo con vuelta del matiz y límites S/V cruzados o fuera de rango.
   - Si una prueba falla, se imprime la condición exacta y su línea.

3. **Ejecución Automatizada Headless (Modo CI sin ventanas):**
   ```bash
   for m in textura canales bordes; do
     ./vision.bin --video ../recursos/video_prueba.mp4 --sin-ventanas --modo $m --salida ../resultados_cpp
   done
   ```
   Procesa el video sintético de prueba (`--sin-ventanas` exige `--video`), genera los videos (`textura.avi`, `canales.avi`, `bordes.avi`) y exporta las capturas de control en `resultados_cpp/`.

4. **Ejecución Interactiva con Cámara Web Física:**
   ```bash
   ./vision.bin --camara 0
   ```
   **Controles en Vivo** (teclas sin distinción de mayúsculas):
   - Tecla `t` o `1`: Modo 1 — Sustitución dinámica de textura por segmentación HSV y máscara $\beta$.
   - Tecla `c` o `2`: Modo 2 — Modulación de canales $\alpha$ (desvanecimiento entre canal Azul y Rojo).
   - Teclas `m` / `v` / `r`: en el Modo 2, mezcla / solo canal G / solo canal R (solo B: trackbar `Vista` = 1).
   - Tecla `b` o `3`: Modo 3 — Lienzo docente de 8 vistas (Video, Gris, Gauss, Laplacian, Sobel X, Sobel Y, Gradiente, Canny).
   - Tecla `g`: Inicia / detiene la **grabación de video** en tiempo real (`grabaciones/demo_<modo>_<fecha>.avi`).
   - Tecla `s` o `p`: Guarda una captura PNG inmediata (`grabaciones/captura_<modo>_<fecha>.png`).
   - Tecla `q` o `ESC`: Salir limpiamente liberando todos los recursos.

---

### Parte 2: Ruido, Filtros y Canny en Python

1. **Ejecución por línea de comandos** (ejecuta el cuaderno, que es la única fuente del experimento, y guarda sus salidas):
   ```bash
   cd parte2_canny
   python ejecutar_canny.py   # equivale a: jupyter nbconvert --to notebook --execute --inplace Practica_2_Parte2_Canny.ipynb
   ```
   Aplica ruido Poisson y Uniforme (semilla 2026), procesa los filtros Gaussiano, Mediana y Bilateral en escalas $3\times 3$ y $7\times 7$, detecta bordes con umbrales estrictamente constantes ($T_l=50, T_h=130$) y genera:
   - `resultados/matriz_12_canny_poisson.png` ($3\times 4$ subplots).
   - `resultados/matriz_12_canny_uniforme.png` ($3\times 4$ subplots).
   - `resultados/metricas_canny.csv` (24 filas con PSNR, SSIM, Densidad, Precisión, Exhaustividad y $F_1$-score con tolerancia espacial $r=2$ px).

2. **Inspección en Jupyter Notebook:**
   ```bash
   jupyter lab Practica_2_Parte2_Canny.ipynb
   ```

---

### Parte 3: Morfología en Imágenes Médicas

1. **Ejecución por línea de comandos** (ejecuta el cuaderno, que es la única fuente del experimento, y guarda sus salidas):
   ```bash
   cd parte3_morfologia
   python ejecutar_morfologia.py   # equivale a: jupyter nbconvert --to notebook --execute --inplace Practica_2_Parte3_Morfologia.ipynb
   ```
   Verifica el SHA-256 de cada imagen contra `datos/procedencia_imagenes_medicas.json` y aplica elementos estructurantes elípticos (`cv2.MORPH_ELLIPSE`) de $5\times 5$, $15\times 15$ y $37\times 37$ sobre tres estudios clínicos reales:
   - Erosión, Dilatación, Top-Hat y Black-Hat.
   - Realce morfológico: $Original + TopHat - BlackHat$ evaluado en `np.int32` para prevenir overflow/underflow, recortado a $[0, 255]$.
   - Binarización automática de Otsu sobre original y realzada.
   - Genera `resultados/metricas_morfologia.csv` con contraste RMS, nitidez Tenengrad y varianza inter-clase de Otsu ($\sigma_B^2$).

2. **Inspección en Jupyter Notebook:**
   ```bash
   jupyter lab Practica_2_Parte3_Morfologia.ipynb
   ```

---

### Compilación del Informe en LaTeX

```bash
cd informe
tectonic main.tex
# O si se utiliza TeX Live estándar:
xelatex main.tex && bibtex main && xelatex main.tex && xelatex main.tex
```
El documento final `main.pdf` cumple rigurosamente con la plantilla institucional UPS (IEEEtran, doble columna, español).

---

## 4. Advertencia de Responsabilidad Médica

> **Principio de No Equivalencia Diagnóstica:**  
> Las técnicas de realce morfológico y segmentación automática basadas en umbralización global (como el método de Otsu) implementadas en esta práctica corresponden a herramientas computacionales de preprocesamiento de bajo nivel.  
> Un área segmentada como hiperintensa o un incremento en el contraste espacial **no constituyen ni reemplazan** un diagnóstico anatomopatológico o radiológico. La confirmación de lesiones pulmonares, estenosis coronarias o nódulos requiere evaluación médica especializada, correlación clínica e histopatológica y calibración estricta en unidades Hounsfield sobre datos DICOM originales.

---

## 5. Contacto Académico
- **Autor:** Josué Sáenz Arias
- **Institución:** Universidad Politécnica Salesiana — Cuenca, Ecuador
- **Periodo Académico:** 2026 – Ciclo 62
