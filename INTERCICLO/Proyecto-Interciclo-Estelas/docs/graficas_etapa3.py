# docs/graficas_etapa3.py
# Gráfica de la Etapa 3 a partir de resultados/etapa3/app_pantalla.txt (mediciones reales en la pantalla; no inventa datos).
# Uso, desde la carpeta del proyecto (necesita matplotlib):
#   /home/josue/vision-computador/python/.venv/bin/python docs/graficas_etapa3.py
import re
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

R = Path(__file__).resolve().parent.parent / "resultados" / "etapa3"
TINTA, TINTA2, APAGADO, REJILLA, BASE, FONDO = "#0b0b0b", "#52514e", "#898781", "#e1e0d9", "#c3c2b7", "#fcfcfb"
PARTES = ["Proceso (con transferencias)", "Escena 3D (textura nueva)", "Presentación VTK", "Resto del bucle"]
COLOR = dict(zip(PARTES, ["#2a78d6", "#eb6834", "#1baf7a", "#eda100"]))  # paleta categórica validada, posiciones 1-4

plt.rcParams.update({
    "font.family": "sans-serif", "font.size": 10, "figure.facecolor": FONDO, "axes.facecolor": FONDO,
    "axes.edgecolor": BASE, "axes.labelcolor": TINTA2, "axes.titlecolor": TINTA, "axes.titlesize": 11,
    "xtick.color": APAGADO, "ytick.color": APAGADO, "xtick.labelcolor": TINTA2, "ytick.labelcolor": TINTA,
    "axes.grid": True, "axes.grid.axis": "x", "grid.color": REJILLA, "grid.linewidth": 0.8,
    "axes.spines.top": False, "axes.spines.right": False, "legend.frameon": False, "legend.labelcolor": TINTA2,
})

# Configuraciones de la gráfica (encabezado en app_pantalla.txt -> etiqueta corta).
CONFIGURACIONES = [
    ("Sin ventanas, CPU", "Sin ventanas · CPU"),
    ("Sin ventanas, OpenCL", "Sin ventanas · OpenCL"),
    ("Ventana 2D, CPU", "Ventana 2D · CPU"),
    ("Ventana 2D, OpenCL", "Ventana 2D · OpenCL"),
    ("VTK plano, CPU", "VTK plano, Intel · CPU"),
    ("VTK plano, OpenCL (dibuja la Intel", "VTK plano, Intel · OpenCL"),
    ("VTK prisma girando 30 grados/s, CPU", "VTK prisma, Intel · CPU"),
    ("VTK prisma girando 30 grados/s, OpenCL", "VTK prisma, Intel · OpenCL"),
    ("VTK plano, OpenCL, Intel SIN vsync", "VTK plano, Intel sin vsync · OpenCL"),
    ("VTK plano, OpenCL, dibuja la NVIDIA", "VTK plano, NVIDIA (PRIME) · OpenCL"),
    ("VTK plano, OpenCL, NVIDIA (PRIME) SIN vsync", "VTK plano, NVIDIA sin vsync · OpenCL"),
]

texto = (R / "app_pantalla.txt").read_text(encoding="utf-8")
secciones = {s.split("\n", 1)[0].strip(): s for s in texto.split("## ")[1:]}

filas = []
for prefijo, etiqueta in CONFIGURACIONES:
    nombre, bloque = next((n, b) for n, b in secciones.items() if n.startswith(prefijo))
    proceso = float(re.search(r"= ([\d.]+) ms \(", bloque).group(1))
    escena = re.search(r"escena \(textura nueva\) ([\d.]+) ms", bloque)
    presentacion = re.search(r"eventos\) ([\d.]+) ms", bloque)
    bucle = float(re.search(r"Bucle completo \(FPS reales\): ([\d.]+) ms", bloque).group(1))
    escena = float(escena.group(1)) if escena else 0.0
    presentacion = float(presentacion.group(1)) if presentacion else 0.0
    resto = max(0.0, bucle - proceso - escena - presentacion)  # medianas: la suma es aproximada
    filas.append((etiqueta, [proceso, escena, presentacion, resto], bucle))

fig, ax = plt.subplots(figsize=(10, 5.6))
for i, (etiqueta, partes, bucle) in enumerate(filas):
    izquierda = 0.0
    for parte, valor in zip(PARTES, partes):
        if valor > 0:
            ax.barh(i, valor, left=izquierda, height=0.6, color=COLOR[parte], edgecolor=FONDO, linewidth=1,
                    label=parte if i == 4 else None, zorder=2)
        izquierda += valor
    ax.annotate(f"{bucle:.1f} ms → {1000 / bucle:.0f} FPS", (izquierda, i), xytext=(5, 0), textcoords="offset points",
                va="center", fontsize=8.5, color=TINTA2)
ax.set_yticks(range(len(filas)), [f[0] for f in filas])
ax.invert_yaxis()
ax.tick_params(axis="y", length=0)
ax.set_xlabel("ms por fotograma (medianas) · primeros 150 fotogramas de vtest.avi, 768×576, sin pausa")
ax.set_xlim(0, max(f[2] for f in filas) * 1.28)
ax.legend(loc="lower right", fontsize=9)
ax.set_title("Latencia del bucle completo y FPS reales, con y sin VTK (pantalla real, OpenCV 4.14)", loc="left")
fig.tight_layout()
fig.savefig(R / "grafica_latencia_con_y_sin_vtk.png", dpi=150)
print("Gráfica en", R / "grafica_latencia_con_y_sin_vtk.png")
