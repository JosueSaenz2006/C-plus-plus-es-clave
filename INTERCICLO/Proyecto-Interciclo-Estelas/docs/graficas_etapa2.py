# docs/graficas_etapa2.py
# Gráficas de la Etapa 2 a partir de las mediciones guardadas en resultados/etapa2/ (no calcula ni inventa datos).
# Uso, desde la carpeta del proyecto (necesita matplotlib):
#   /home/josue/vision-computador/python/.venv/bin/python docs/graficas_etapa2.py
import csv
import re
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

R = Path(__file__).resolve().parent.parent / "resultados" / "etapa2"
PIPELINES = ["CPU (Mat, IPP)", "CPU (Mat, sin IPP)", "OpenCL (UMat)"]  # orden fijo: el color sigue al pipeline
COLOR = dict(zip(PIPELINES, ["#2a78d6", "#eb6834", "#1baf7a"]))  # paleta categórica validada, posiciones 1-3
NOMBRE = dict(zip(PIPELINES, ["CPU, OpenCV por defecto (IPP)", "CPU sin IPP", "OpenCL (UMat, GPU)"]))
TINTA, TINTA2, APAGADO, REJILLA, BASE, FONDO = "#0b0b0b", "#52514e", "#898781", "#e1e0d9", "#c3c2b7", "#fcfcfb"

plt.rcParams.update({
    "font.family": "sans-serif", "font.size": 10, "figure.facecolor": FONDO, "axes.facecolor": FONDO,
    "axes.edgecolor": BASE, "axes.labelcolor": TINTA2, "axes.titlecolor": TINTA, "axes.titlesize": 11,
    "xtick.color": APAGADO, "ytick.color": APAGADO, "xtick.labelcolor": TINTA2, "ytick.labelcolor": TINTA2,
    "axes.grid": True, "axes.grid.axis": "y", "grid.color": REJILLA, "grid.linewidth": 0.8,
    "axes.spines.top": False, "axes.spines.right": False, "legend.frameon": False, "legend.labelcolor": TINTA2,
})

filas = list(csv.DictReader(open(R / "benchmark" / "benchmark.csv", encoding="utf-8")))


def dato(config, ancho, pipeline, campo):
    for f in filas:
        if f["configuracion"] == config and int(f["ancho"]) == ancho and f["pipeline"] == pipeline:
            return float(f[campo])
    raise KeyError((config, ancho, pipeline))


def barras(ax, grupos, valores, formato):
    """Barras agrupadas: un grupo por categoría, una barra por pipeline, valor encima en tinta de texto."""
    ancho = 0.2
    for i, p in enumerate(PIPELINES):
        xs = [g + (i - 1) * (ancho + 0.03) for g in range(len(grupos))]  # 0,03 = separación entre barras
        for x, v in zip(xs, valores[p]):
            ax.bar(x, v, ancho, color=COLOR[p], label=NOMBRE[p] if x == xs[0] else None, zorder=2)
            ax.annotate(formato(v), (x, v), xytext=(0, 3), textcoords="offset points", ha="center",
                        va="bottom", fontsize=8.5, color=TINTA2)
    ax.set_xticks(range(len(grupos)), grupos)
    ax.tick_params(axis="x", length=0)
    ax.legend(loc="upper left", ncols=3, fontsize=9, bbox_to_anchor=(0, 1.0))


# 1) FPS del pipeline con los parámetros por defecto, por resolución.
resoluciones = [(640, "640×480"), (1280, "1280×720"), (1920, "1920×1080")]
fps = {p: [dato("defecto (k=11, d=9)", w, p, "fps") for w, _ in resoluciones] for p in PIPELINES}
fig, ax = plt.subplots(figsize=(8, 4.2))
barras(ax, [r for _, r in resoluciones], fps, lambda v: f"{v:.0f}")
ax.set_ylabel("FPS del pipeline (1000 / ms por fotograma)")
ax.set_ylim(0, max(max(v) for v in fps.values()) * 1.18)
ax.set_title("FPS con los parámetros por defecto (k = 11, d = 9), fotogramas seguidos", loc="left")
fig.tight_layout()
fig.savefig(R / "grafica_fps_por_resolucion.png", dpi=150)

# 2) Carga dinámica a 1280×720: ms por fotograma al subir el kernel DoG y el bilateral.
fig, (izq, der) = plt.subplots(1, 2, figsize=(10, 4.2), sharey=False)
for ax, nombres, xs, titulo, etiqueta in [
    (izq, ["k=5", "defecto (k=11, d=9)", "k=21", "k=31"], [5, 11, 21, 31],
     "Kernel DoG propio (d = 9); en CPU, DFT desde k = 9", "tamaño k del kernel"),
    (der, ["d=5", "defecto (k=11, d=9)", "d=15", "d=25"], [5, 9, 15, 25], "Filtro bilateral (k = 11)", "diámetro d del bilateral"),
]:
    for p in PIPELINES:
        ys = [dato(n, 1280, p, "total_ms") for n in nombres]
        ax.plot(xs, ys, color=COLOR[p], linewidth=2, marker="o", markersize=5, label=NOMBRE[p], zorder=2)
        ax.annotate(f"{ys[-1]:.1f} ms", (xs[-1], ys[-1]), xytext=(6, 0), textcoords="offset points",
                    va="center", fontsize=8.5, color=TINTA2)
    ax.set_xticks(xs)
    ax.set_xlim(xs[0] - 1, xs[-1] + 6)
    ax.set_ylim(bottom=0)
    ax.set_xlabel(etiqueta)
    ax.set_title(titulo, loc="left")
izq.set_ylabel("ms por fotograma a 1280×720 (mediana)")
fig.legend(*izq.get_legend_handles_labels(), loc="lower center", ncols=3, fontsize=9)
fig.suptitle("Carga dinámica a 1280×720: el bilateral dispara la CPU; OpenCL se queda entre 3 y 4 ms", x=0.01,
             ha="left", color=TINTA, fontsize=11)
fig.tight_layout(rect=(0, 0.07, 1, 1))
fig.savefig(R / "grafica_carga_kernel_bilateral.png", dpi=150)

# 3) Memoria de la aplicación en cada modo (procesos separados, vtest.avi completo).
texto = (R / "app_cpu_vs_opencl.txt").read_text(encoding="utf-8")
secciones = {
    "CPU (Mat, IPP)": r"## CPU \(Mat, IPP.*?(?=\n## )",
    "CPU (Mat, sin IPP)": r"## CPU \(Mat, sin IPP.*?(?=\n## )",
    "OpenCL (UMat)": r"## OpenCL \(UMat\).*?(?=\n## )",
}
memoria = {}
for p, patron in secciones.items():
    bloque = re.search(patron, texto, re.S).group(0)
    ram, vram = re.search(r"RAM pico \(VmHWM\) ([\d.]+) MB \| VRAM del proceso ([\d.]+) MB", bloque).groups()
    memoria[p] = [float(ram), float(vram)]
fig, ax = plt.subplots(figsize=(8, 4.2))
barras(ax, ["RAM pico del proceso (VmHWM)", "VRAM del proceso (nvidia-smi)"], memoria, lambda v: f"{v:.0f} MB")
ax.set_ylabel("MB")
ax.set_ylim(0, max(max(v) for v in memoria.values()) * 1.18)
ax.set_title("Memoria de la aplicación en cada modo (vtest.avi, 795 fotogramas)", loc="left")
fig.tight_layout()
fig.savefig(R / "grafica_memoria_por_modo.png", dpi=150)
print("Gráficas en", R)

# 4) Evidencia de uso de la GPU: uso según nvidia-smi (cada 200 ms) durante la primera corrida del benchmark,
#    con las ventanas de medición de cada pipeline (hora_inicio..hora_fin del CSV).
from datetime import datetime


def segundos(hora):  # "10:30:12.345" -> segundos desde medianoche
    h, m, s = hora.split(":")
    return int(h) * 3600 + int(m) * 60 + float(s)


monitor = []
with open(R / "nvidia_smi_monitor.csv", encoding="utf-8") as f:
    for fila in csv.DictReader(f, skipinitialspace=True):
        hora = datetime.strptime(fila["timestamp"], "%Y/%m/%d %H:%M:%S.%f")
        uso = fila["utilization.gpu [%]"].replace("%", "").strip()
        monitor.append((hora.hour * 3600 + hora.minute * 60 + hora.second + hora.microsecond / 1e6, float(uso)))
inicio = monitor[0][0]
ventanas = {p: [(segundos(f["hora_inicio"]), segundos(f["hora_fin"])) for f in filas if f["pipeline"] == p]
            for p in PIPELINES}
print("Uso medio de la GPU (nvidia-smi) dentro de las ventanas de medición de cada pipeline:")
for p in PIPELINES:
    usos = [u for t, u in monitor if any(a <= t <= b for a, b in ventanas[p])]
    print(f"  {p}: {sum(usos) / len(usos):.1f} % ({len(usos)} muestras)")
fig, ax = plt.subplots(figsize=(10, 4))
for p in PIPELINES:  # franjas: mientras se mide cada pipeline; sin franja = comparación CPU/OpenCL (usa las dos)
    for i, (a, b) in enumerate(ventanas[p]):
        ax.axvspan((a - inicio) / 60, (b - inicio) / 60, color=COLOR[p], alpha=0.22, linewidth=0,
                   label=f"midiendo {NOMBRE[p]}" if i == 0 else None, zorder=1)
ax.plot([(t - inicio) / 60 for t, _ in monitor], [u for _, u in monitor], color=TINTA2, linewidth=1, zorder=2,
        label="uso de la GPU (nvidia-smi, cada 200 ms)")
ax.set_xlabel("minutos desde el inicio del benchmark (sin franja: comparación de equivalencia, que usa CPU y OpenCL)")
ax.set_ylabel("uso de la GPU (%)")
ax.set_ylim(0, 100)
ax.set_xlim(0, (monitor[-1][0] - inicio) / 60)
ax.legend(loc="upper center", fontsize=8.5, ncols=2, bbox_to_anchor=(0.5, -0.2))
ax.set_title("Mientras se mide la CPU la GPU queda en reposo (0–0,3 %); el uso sube solo cuando corre OpenCL", loc="left")
fig.tight_layout()
fig.savefig(R / "grafica_uso_gpu_benchmark.png", dpi=150)
