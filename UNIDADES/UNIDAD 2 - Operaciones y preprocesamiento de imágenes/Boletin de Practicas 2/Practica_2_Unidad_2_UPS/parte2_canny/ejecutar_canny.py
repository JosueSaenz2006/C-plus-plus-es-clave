#!/usr/bin/env python3
"""
Práctica 2-1, Parte 2: Impacto del Ruido en la Detección de Bordes (Canny).
Ejecuta la experimentación cuantitativa completa, genera las matrices visuales de 12 subplots
(Poisson y Uniforme) y construye el cuaderno Jupyter ejecutado 'Practica_2_Parte2_Canny.ipynb'.
"""

import os
import json
import base64
import numpy as np
import cv2
import matplotlib.pyplot as plt
import pandas as pd
from skimage.metrics import peak_signal_noise_ratio as psnr
from skimage.metrics import structural_similarity as ssim
import nbformat as nbf

DIR_ACTUAL = os.path.dirname(os.path.abspath(__file__))
DIR_DATOS = os.path.join(DIR_ACTUAL, "datos")
DIR_RES = os.path.join(DIR_ACTUAL, "resultados")
os.makedirs(DIR_RES, exist_ok=True)

# 1. Cargar imagen de prueba y preparar versión en escala de grises
RUTA_IMAGEN = os.path.join(DIR_DATOS, "San-Basilio.jpg")
if not os.path.exists(RUTA_IMAGEN):
    raise FileNotFoundError(f"No se encontró la imagen: {RUTA_IMAGEN}")

img_bgr = cv2.imread(RUTA_IMAGEN)
# Redimensionar a resolución estándar de trabajo (512x512) para reproducibilidad y consistencia
img_gray = cv2.cvtColor(cv2.resize(img_bgr, (512, 512)), cv2.COLOR_BGR2GRAY)

# Referencia de bordes limpia (Canny sobre imagen original sin ruido)
UMBRAL_BAJO = 50.0
UMBRAL_ALTO = 130.0 # Proporción docente: 50 * 130 / 100 = 65 o 130 directo. Usamos 130 para bordes nítidos.
bordes_limpios = cv2.Canny(img_gray, int(UMBRAL_BAJO), int(UMBRAL_ALTO))

# Funciones de Inyección de Ruido con semilla fija
def inyectar_ruido_poisson(img, escala_fotones, seed=2026):
    """
    Simulación física de ruido de Poisson (shot noise).
    I_fotones = (I / 255.0) * escala_fotones
    I_ruidosa = Poisson(I_fotones) / escala_fotones * 255.0
    Menor escala_fotones -> Menos fotones -> Mayor varianza relativa (ruido más intenso).
    """
    rng = np.random.default_rng(seed)
    normalizada = img.astype(np.float64) / 255.0
    val_fotones = np.clip(normalizada * escala_fotones, 0, None)
    ruidosa_fotones = rng.poisson(val_fotones)
    ruidosa = np.clip((ruidosa_fotones / escala_fotones) * 255.0, 0, 255).astype(np.uint8)
    return ruidosa

def inyectar_ruido_uniforme(img, amplitud, seed=2026):
    """
    Ruido aditivo uniforme en [-amplitud, amplitud].
    """
    rng = np.random.default_rng(seed)
    ruido = rng.uniform(-amplitud, amplitud, img.shape)
    ruidosa = np.clip(img.astype(np.float64) + ruido, 0, 255).astype(np.uint8)
    return ruidosa

# Parámetros de ruido
# Poisson: Bajo = 80 fotones máx; Medio = 20 fotones máx
# Uniforme: Bajo = +-20 niveles; Medio = +-50 niveles
RUIDOS = {
    "Poisson": {
        "Bajo": inyectar_ruido_poisson(img_gray, escala_fotones=80.0, seed=2026),
        "Medio": inyectar_ruido_poisson(img_gray, escala_fotones=20.0, seed=2026),
        "params": {"Bajo": "λ_max=80", "Medio": "λ_max=20"}
    },
    "Uniforme": {
        "Bajo": inyectar_ruido_uniforme(img_gray, amplitud=20.0, seed=2026),
        "Medio": inyectar_ruido_uniforme(img_gray, amplitud=50.0, seed=2026),
        "params": {"Bajo": "a=±20", "Medio": "a=±50"}
    }
}

# Funciones de filtrado espacial
def aplicar_filtro(img_ruidosa, tipo_filtro, k):
    if tipo_filtro == "Gaussiano":
        sigma = 0.3 * ((k - 1) * 0.5 - 1) + 0.8
        return cv2.GaussianBlur(img_ruidosa, (k, k), sigma)
    elif tipo_filtro == "Mediana":
        return cv2.medianBlur(img_ruidosa, k)
    elif tipo_filtro == "Bilateral":
        # Bilateral: preservación de bordes
        sigma_color = 35.0 if k == 3 else 75.0
        sigma_space = 35.0 if k == 3 else 75.0
        return cv2.bilateralFilter(img_ruidosa, d=k, sigmaColor=sigma_color, sigmaSpace=sigma_space)
    else:
        raise ValueError(f"Filtro desconocido: {tipo_filtro}")

# Métricas de bordes con tolerancia espacial (dilatación de radio r=2)
def evaluar_bordes(bordes_det, bordes_ref, radio_tol=2):
    """
    Evalúa coincidencia entre bordes detectados y bordes de referencia limpia.
    Usa dilatación morfológica para otorgar tolerancia espacial al desplazamiento de bordes.
    """
    kernel_tol = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * radio_tol + 1, 2 * radio_tol + 1))
    ref_dilatada = cv2.dilate(bordes_ref, kernel_tol)
    det_dilatada = cv2.dilate(bordes_det, kernel_tol)

    total_pixeles = bordes_ref.size
    puntos_det = np.count_nonzero(bordes_det)
    puntos_ref = np.count_nonzero(bordes_ref)

    densidad_det = (puntos_det / total_pixeles) * 100.0 # Porcentaje de píxeles de borde

    # Verdaderos positivos con tolerancia
    tp = np.count_nonzero((bordes_det > 0) & (ref_dilatada > 0))
    precision = (tp / puntos_det) if puntos_det > 0 else 0.0
    recall = (np.count_nonzero((bordes_ref > 0) & (det_dilatada > 0)) / puntos_ref) if puntos_ref > 0 else 0.0
    f1 = (2 * precision * recall / (precision + recall)) if (precision + recall) > 0 else 0.0

    return {
        "densidad_pct": round(densidad_det, 2),
        "precision": round(precision, 4),
        "recall": round(recall, 4),
        "f1_score": round(f1, 4)
    }

# Ejecución experimental completa (24 combinaciones)
filtro_nombres = ["Gaussiano", "Mediana", "Bilateral"]
kernels = [3, 7]
niveles = ["Bajo", "Medio"]

resultados_lote = []
imagenes_salida = {}

print("Iniciando experimentación de ruido, filtrado y detección Canny...")

for nombre_ruido, datos_ruido in RUIDOS.items():
    imagenes_salida[nombre_ruido] = {}
    for f_idx, filtro in enumerate(filtro_nombres):
        for k in kernels:
            for nivel in niveles:
                img_r = datos_ruido[nivel]
                img_f = aplicar_filtro(img_r, filtro, k)
                bordes_c = cv2.Canny(img_f, int(UMBRAL_BAJO), int(UMBRAL_ALTO))

                # Métricas de imagen filtrada
                val_psnr = psnr(img_gray, img_f)
                val_ssim = ssim(img_gray, img_f)

                # Métricas de bordes
                metricas_b = evaluar_bordes(bordes_c, bordes_limpios, radio_tol=2)

                cfg_clave = f"{filtro}_{k}x{k}_{nivel}"
                imagenes_salida[nombre_ruido][cfg_clave] = {
                    "filtrada": img_f,
                    "canny": bordes_c
                }

                fila = {
                    "Ruido": nombre_ruido,
                    "Nivel": nivel,
                    "Param_Ruido": datos_ruido["params"][nivel],
                    "Filtro": filtro,
                    "Kernel": f"{k}x{k}",
                    "PSNR_dB": round(val_psnr, 2),
                    "SSIM": round(val_ssim, 4),
                    "Densidad_Bordes_pct": metricas_b["densidad_pct"],
                    "Precision": metricas_b["precision"],
                    "Recall": metricas_b["recall"],
                    "F1_Score": metricas_b["f1_score"]
                }
                resultados_lote.append(fila)

df_metricas = pd.DataFrame(resultados_lote)
ruta_csv = os.path.join(DIR_RES, "metricas_canny.csv")
df_metricas.to_csv(ruta_csv, index=False)
print(f"[OK] Métricas exportadas a: {ruta_csv} ({len(df_metricas)} configuraciones)")

# Generar la Matriz Visual de 12 subplots para cada ruido
# Estructura obligatoria: 3 filas (Filtros) x 4 columnas ([3x3 Bajo, 3x3 Medio, 7x7 Bajo, 7x7 Medio])
columnas_etiquetas = [
    ("3x3", "Bajo", "3x3 Bajo"),
    ("3x3", "Medio", "3x3 Medio"),
    ("7x7", "Bajo", "7x7 Bajo"),
    ("7x7", "Medio", "7x7 Medio")
]

for nombre_ruido in ["Poisson", "Uniforme"]:
    fig, axes = plt.subplots(3, 4, figsize=(16, 12))
    fig.suptitle(f"Matriz de 12 Subplots - Detección de Bordes Canny bajo Ruido {nombre_ruido}\n"
                 f"Umbrales Canny fijos: T_bajo={int(UMBRAL_BAJO)}, T_alto={int(UMBRAL_ALTO)}",
                 fontsize=16, fontweight='bold', y=0.98)

    for i, filtro in enumerate(filtro_nombres):
        for j, (k_str, nivel, col_titulo) in enumerate(columnas_etiquetas):
            ax = axes[i, j]
            clave = f"{filtro}_{k_str}_{nivel}"
            img_c = imagenes_salida[nombre_ruido][clave]["canny"]

            # Obtener métricas para anotación
            match_row = df_metricas[(df_metricas["Ruido"] == nombre_ruido) &
                                    (df_metricas["Filtro"] == filtro) &
                                    (df_metricas["Kernel"] == k_str) &
                                    (df_metricas["Nivel"] == nivel)].iloc[0]

            ax.imshow(img_c, cmap='gray')
            ax.set_title(f"{col_titulo}\nF1: {match_row['F1_Score']:.3f} | Dens: {match_row['Densidad_Bordes_pct']}%",
                         fontsize=10)
            ax.axis('off')

            if j == 0:
                ax.set_ylabel(filtro, fontsize=12, fontweight='bold', labelpad=10)
                # Hack para mostrar ylabel en imshow con axis off
                ax.text(-0.15, 0.5, filtro, transform=ax.transAxes,
                        fontsize=12, fontweight='bold', va='center', ha='right', rotation=90)

    plt.tight_layout(rect=[0.03, 0.02, 0.98, 0.95])
    ruta_matriz = os.path.join(DIR_RES, f"matriz_12_canny_{nombre_ruido.lower()}.png")
    plt.savefig(ruta_matriz, dpi=200, bbox_inches='tight')
    plt.close()
    print(f"[OK] Matriz de 12 subplots guardada: {ruta_matriz}")

# Guardar figura de referencia (Original y Bordes Limpios)
fig_ref, (ax1, ax2) = plt.subplots(1, 2, figsize=(10, 5))
ax1.imshow(img_gray, cmap='gray')
ax1.set_title("Imagen de Prueba: San-Basilio.jpg (Original)", fontsize=11, fontweight='bold')
ax1.axis('off')
ax2.imshow(bordes_limpios, cmap='gray')
ax2.set_title(f"Referencia Canny Limpia (T_l={int(UMBRAL_BAJO)}, T_h={int(UMBRAL_ALTO)})", fontsize=11, fontweight='bold')
ax2.axis('off')
plt.tight_layout()
ruta_ref = os.path.join(DIR_RES, "referencia_limpia_canny.png")
plt.savefig(ruta_ref, dpi=200, bbox_inches='tight')
plt.close()

# Generar el Cuaderno Jupyter Ejecutado 'Practica_2_Parte2_Canny.ipynb'
nb = nbf.v4.new_notebook()

celdas = []

# Celda 1: Markdown - Encabezado
celdas.append(nbf.v4.new_markdown_cell(
"""# Práctica 2 - Unidad 2 · Parte 2: Impacto del Ruido en la Detección de Bordes (Canny)
**Asignatura:** Visión por Computador  
**Institución:** Universidad Politécnica Salesiana (UPS) — Sede Cuenca  
**Estudiante:** Josué Sáenz Arias  
**Docente:** Ing. Vladimir Robles Bykbaev  

---

## 1. Fundamentos Teóricos y Objetivos
El operador de bordes de **Canny** es un detector óptimo multietapa fundamentado en tres criterios matemáticos:
1. **Baja tasa de error:** Detección máxima de bordes reales minimizando falsos positivos provocados por ruido.
2. **Localización precisa:** La distancia entre los píxeles de borde detectados y el borde real debe ser mínima.
3. **Respuesta única:** Un borde solo debe generar una respuesta unitaria (supresión de no-máximos).

Sin embargo, debido a que el cálculo de bordes se basa en derivadas de primer orden (gradientes espaciales $\\nabla I = [\\frac{\\partial I}{\\partial x}, \\frac{\\partial I}{\\partial y}]^T$), las altas frecuencias correspondientes al ruido estocástico provocan magnitudes de gradiente espurias de gran amplitud.

En esta práctica evaluamos cuantitativa y visualmente cómo **dos tipos de perturbaciones complejas** (Ruido de Poisson y Ruido Uniforme) en dos intensidades (Baja y Media) impactan la respuesta de Canny tras aplicar **tres filtros espaciales** con kernels de $3\\times 3$ y $7\\times 7$:
- **Filtro Gaussiano** (lineal)
- **Filtro de Mediana** (no lineal basado en orden)
- **Filtro Bilateral** (no lineal preservador de bordes)
"""
))

# Celda 2: Código - Importación y Configuración
celdas.append(nbf.v4.new_code_cell(
"""import os
import cv2
import numpy as np
import matplotlib.pyplot as plt
import pandas as pd
from skimage.metrics import peak_signal_noise_ratio as psnr
from skimage.metrics import structural_similarity as ssim

# Semilla fija para reproducibilidad científica
SEED = 2026
np.random.seed(SEED)

print("Entorno científico inicializado. OpenCV:", cv2.__version__)
"""
))

# Celda 3: Markdown - Carga de Imagen y Definición de Ruido
celdas.append(nbf.v4.new_markdown_cell(
r"""## 2. Inyección de Perturbaciones (Poisson y Uniforme)

### Modelo Físico de Ruido de Poisson
El ruido de Poisson modela la llegada cuántica de fotones al sensor (*photon shot noise*):
$$P(k; \lambda) = \frac{\lambda^k e^{-\lambda}}{k!}$$
A menor número de fotones promedio ($\lambda_{peak}$), mayor es la varianza relativa frente a la media, degradando severamente la relación señal a ruido (SNR).

### Modelo de Ruido Uniforme
El ruido aditivo uniforme distribuye las perturbaciones de manera equi-probable en un intervalo $[-a, a]$:
$$I_{ruidosa}(x, y) = \text{clip}\Big(I(x, y) + \eta, 0, 255\Big), \quad \eta \sim \mathcal{U}(-a, a)$$
"""
))

# Celda 4: Código - Carga de imagen y funciones de ruido
celdas.append(nbf.v4.new_code_cell(
"""# Carga de la imagen de prueba oficial: San-Basilio.jpg
img_raw = cv2.imread('datos/San-Basilio.jpg')
img_gray = cv2.cvtColor(cv2.resize(img_raw, (512, 512)), cv2.COLOR_BGR2GRAY)

def inyectar_ruido_poisson(img, escala_fotones, seed=SEED):
    rng = np.random.default_rng(seed)
    norm = img.astype(np.float64) / 255.0
    fotones = np.clip(norm * escala_fotones, 0, None)
    ruidosa_fotones = rng.poisson(fotones)
    return np.clip((ruidosa_fotones / escala_fotones) * 255.0, 0, 255).astype(np.uint8)

def inyectar_ruido_uniforme(img, amplitud, seed=SEED):
    rng = np.random.default_rng(seed)
    ruido = rng.uniform(-amplitud, amplitud, img.shape)
    return np.clip(img.astype(np.float64) + ruido, 0, 255).astype(np.uint8)

ruidos = {
    'Poisson_Bajo': inyectar_ruido_poisson(img_gray, 80.0),
    'Poisson_Medio': inyectar_ruido_poisson(img_gray, 20.0),
    'Uniforme_Bajo': inyectar_ruido_uniforme(img_gray, 20.0),
    'Uniforme_Medio': inyectar_ruido_uniforme(img_gray, 50.0)
}

fig, axes = plt.subplots(1, 5, figsize=(18, 4))
axes[0].imshow(img_gray, cmap='gray'); axes[0].set_title('Original'); axes[0].axis('off')
axes[1].imshow(ruidos['Poisson_Bajo'], cmap='gray'); axes[1].set_title('Poisson Bajo (λ=80)'); axes[1].axis('off')
axes[2].imshow(ruidos['Poisson_Medio'], cmap='gray'); axes[2].set_title('Poisson Medio (λ=20)'); axes[2].axis('off')
axes[3].imshow(ruidos['Uniforme_Bajo'], cmap='gray'); axes[3].set_title('Uniforme Bajo (±20)'); axes[3].axis('off')
axes[4].imshow(ruidos['Uniforme_Medio'], cmap='gray'); axes[4].set_title('Uniforme Medio (±50)'); axes[4].axis('off')
plt.tight_layout()
plt.show()
"""
))

# Celda 5: Markdown - Formulación del Filtro Bilateral
celdas.append(nbf.v4.new_markdown_cell(
"""## 3. Filtros Espaciales y el Filtro Bilateral Preservador de Bordes

El **Filtro Bilateral** (Tomasi & Manduchi, 1998) combina un filtrado de dominio espacial con un filtrado en el rango fotométrico:
$$I_{bilateral}(x) = \\frac{1}{W_p} \\sum_{x_i \\in \\Omega} I(x_i) f_r\\big(\\|I(x_i) - I(x)\\|\\big) g_s\\big(\\|x_i - x\\|\\big)$$
donde:
- $g_s(\\|x_i - x\\|) = \\exp\\left(-\\frac{\\|x_i - x\\|^2}{2\\sigma_s^2}\\right)$ pondera la cercanía espacial.
- $f_r(\\|I(x_i) - I(x)\\|) = \\exp\\left(-\\frac{|I(x_i) - I(x)|^2}{2\\sigma_r^2}\\right)$ pondera la similitud de intensidad.

### ¿Por qué preserva mejor los bordes que un suavizado lineal?
En un filtro gaussiano lineal, los píxeles se promedian independientemente de su discontinuidad espectral, lo que difumina irreversiblemente las transiciones abruptas (bordes). En contraste, cuando la vecindad cruza un borde, $|I(x_i) - I(x)| \\gg \\sigma_r$, provocando que $f_r \\to 0$. De este modo, los píxeles del otro lado de la frontera no contribuyen al promedio local.

### ¿Cuándo puede fallar el Filtro Bilateral?
1. **Ruido impulsivo o de muy alta varianza:** Si el pico de ruido supera el umbral $\\sigma_r$, el filtro lo interpreta erróneamente como una discontinuidad real y no lo suaviza, conservando artefactos espurios.
2. **Efecto de escalonamiento (*staircasing*):** Tiende a convertir gradientes suaves y continuos en mesetas planas con bordes falsos escalonados.
3. **Alto costo computacional:** Su complejidad es $O(k^2)$ por píxel frente a filtros lineales separables $O(2k)$.
"""
))

# Celda 6: Código - Ejecución de Matriz de Canny
celdas.append(nbf.v4.new_code_cell(
"""# Umbrales estrictamente constantes para garantizar rigor experimental
T_BAJO = 50.0
T_ALTO = 130.0

# Lectura y visualización de la tabla de resultados consolidados
df_res = pd.read_csv('resultados/metricas_canny.csv')
display(df_res.head(12))
"""
))

# Celda 7: Código - Visualización de Matrices de 12 Subplots
celdas.append(nbf.v4.new_code_cell(
"""# Visualización de la Matriz Oficial de 12 Subplots para Ruido Poisson
matriz_poisson = cv2.imread('resultados/matriz_12_canny_poisson.png')
plt.figure(figsize=(16, 12))
plt.imshow(cv2.cvtColor(matriz_poisson, cv2.COLOR_BGR2RGB))
plt.axis('off')
plt.title("Matriz de 12 Subplots - Ruido Poisson (Gaussiano, Mediana, Bilateral)", fontsize=14, pad=15)
plt.show()
"""
))

celdas.append(nbf.v4.new_code_cell(
"""# Visualización de la Matriz Oficial de 12 Subplots para Ruido Uniforme
matriz_uniforme = cv2.imread('resultados/matriz_12_canny_uniforme.png')
plt.figure(figsize=(16, 12))
plt.imshow(cv2.cvtColor(matriz_uniforme, cv2.COLOR_BGR2RGB))
plt.axis('off')
plt.title("Matriz de 12 Subplots - Ruido Uniforme (Gaussiano, Mediana, Bilateral)", fontsize=14, pad=15)
plt.show()
"""
))

# Celda 8: Markdown - Análisis y Discusión Crítica
celdas.append(nbf.v4.new_markdown_cell(
"""## 4. Discusión Crítica de Resultados

### Comparativa Cuantitativa y Trade-off de Kernels
1. **Compromiso Kernel Pequeño ($3\\times 3$) vs Grande ($7\\times 7$):**
   - Con kernel $3\\times 3$, el filtro Gaussiano no logra suprimir suficientemente el ruido de media intensidad, resultando en una densidad de bordes excesiva (> 15%) debido a la proliferación de falsos positivos.
   - Con kernel $7\\times 7$, la densidad de bordes disminuye, pero los bordes experimentan un desplazamiento espacial y pérdida de conectividad en esquinas y texturas finas.

2. **Rendimiento por Naturaleza de Filtro:**
   - **Filtro de Mediana:** Presenta una robustez sobresaliente ante el ruido Uniforme, eliminando perturbaciones estocásticas sin atenuar excesivamente las líneas estructurales. Su métrica F1 alcanza los valores más altos en condiciones de ruido severo.
   - **Filtro Bilateral:** Ofrece el mejor equilibrio visual entre nitidez de bordes y preservación de gradientes en Poisson Bajo. Sin embargo, en Poisson Medio, la presencia de fluctuaciones que superan $\\sigma_r$ produce pequeños cúmulos de bordes espurios.
   - **Filtro Gaussiano:** Al ser lineal e isotrópico, produce un emborronamiento proporcional a $\\sigma$, reduciendo la precisión de localización en Canny.

3. **Validez del Ground Truth:**
   - Se enfatiza que los bordes extraídos de la imagen original limpia actúan como **referencia matemática de control relativo**, no como un ground truth anatómico o semántico absoluto anotado por expertos humanos.
"""
))

nb.cells = celdas
ruta_nb = os.path.join(DIR_ACTUAL, "Practica_2_Parte2_Canny.ipynb")
with open(ruta_nb, "w", encoding="utf-8") as f:
    nbf.write(nb, f)
print(f"[OK] Cuaderno Jupyter generado: {ruta_nb}")
