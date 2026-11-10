# Rúbrica Oficial de Evaluación — Práctica 2, Unidad 2 (UPS)
**Materia:** Visión por Computador  
**Universidad Politécnica Salesiana — Cuenca**

## Criterios de Evaluación y Códigos de Retroalimentación

### 1. Segmentación y Álgebra Matricial C++ (`ERR_CPP_MASK`)
- **Descripción:** Implementación de reemplazo dinámico de textura mediante segmentación en espacio de color HSV (`cv::inRange`), limpieza de máscara binaria, suavizado anti-aliasing y cálculo de máscara continua $\beta \in [0, 1]$.
- **Requisito Técnico:** Fusión matricial estricta en punto flotante `CV_32F`:
  $$I_{fusion} = (1 - \beta) \cdot I_{base} + \beta \cdot I_{textura}$$
  utilizando `cv::multiply` y operaciones matriciales reales (prohibido sustituir por `cv::copyTo` binario).
- **Mezcla de Canales:** Control por trackbar $\alpha \in [0, 1]$ para visualizar en escala de grises:
  $$Salida(x,y) = (1 - \alpha) \cdot B(x,y) + \alpha \cdot R(x,y)$$
- **Lienzo Docente:** 8 vistas en cuadrícula $4\times 2$ con corrección de defectos del código de referencia (manejo de frames vacíos, kernels nulos, liberación de memoria).
- **Verificación:** Suite de pruebas unitarias automatizadas (CTest) para validación matemática en CI/CD sin cámara web física.

### 2. Ruido y Filtros Espaciales en Python (`ERR_NOISE_FILTERS`)
- **Descripción:** Evaluación comparativa de degradación por ruido y restauración espacial sobre una imagen patrón de referencia.
- **Modelos de Ruido:** Ruido de Poisson (dependiente de señal/fotones) y Ruido Uniforme aditivo en intensidades baja y media con semilla determinista.
- **Filtros Espaciales:** Filtro Gaussiano lineal, Filtro de Mediana no lineal y Filtro Bilateral con preservación de bordes, evaluados con tamaños de ventana $3\times 3$ y $7\times 7$ (24 combinaciones totales).
- **Métricas:** PSNR, SSIM, densidad de bordes, precisión, exhaustividad y $F_1$-score con tolerancia espacial ($r=2$ px).

### 3. Matriz Visual de Canny (`ERR_CANNY_MATRIX`)
- **Descripción:** Generación de matriz gráfica estricta de 12 subplots ($3\text{ filas} \times 4\text{ columnas}$) para cada tipo de ruido:
  - Filas: Filtro Gaussiano, Mediana, Bilateral.
  - Columnas: $3\times 3$ Bajo, $3\times 3$ Medio, $7\times 7$ Bajo, $7\times 7$ Medio.
- **Control Experimental:** Umbrales de Canny estrictamente fijos y constantes ($T_{bajo}=50, T_{alto}=130$) en todas las comparaciones. No confundir el valor del trackbar con el umbral alto real ($T_{alto} = T_{bajo} \cdot valor / 100$).

### 4. Morfología en Imágenes Médicas (`ERR_MORPHOLOGY`)
- **Descripción:** Aplicación de operadores morfológicos multiescala sobre tres imágenes médicas reales verificables (Radiografía de tórax PA, Angiografía coronaria, Tomografía computarizada de tórax) con licencia abierta y hash criptográfico SHA-256.
- **Operaciones:** Erosión, Dilatación, Top-Hat y Black-Hat con elementos estructurantes elípticos (`cv2.MORPH_ELLIPSE`) en escalas $5\times 5$, $15\times 15$ y $37\times 37$.
- **Realce Morfológico Obligatorio:**
  $$I_{realzada} = I_{original} + TopHat - BlackHat$$
  evaluado en aritmética con signo de precisión extendida (`np.int32`) para evitar overflow o underflow antes de saturar a $[0, 255]$.
- **Segmentación:** Binarización automática por método de Otsu sobre original y realzada.

### 5. Análisis Crítico y Discusión Técnica (`ERR_ANALYSIS`)
- **Descripción:** Discusión teórica y cuantitativa sustentada en la literatura de procesamiento de imágenes.
- **Aspectos Obligatorios:**
  - Análisis de trade-offs del filtro bilateral (por qué preserva bordes en gradientes suaves y por qué falla ante picos de ruido de alta amplitud con ventanas pequeñas).
  - Justificación de la escala del elemento estructurante morfológico según la anatomía diana.
  - **Advertencia médica explícita:** El principio de no equivalencia entre segmentación automática/aumento de contraste y diagnóstico de patología anatomopatológica.
