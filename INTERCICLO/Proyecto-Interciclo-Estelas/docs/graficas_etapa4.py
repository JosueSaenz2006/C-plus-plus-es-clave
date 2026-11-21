# docs/graficas_etapa4.py
# Evolución del rendimiento de la app Android a partir de un registro_*.csv que la app escribe (una fila por segundo,
# medianas de ese segundo). No inventa datos: solo dibuja lo que hay en el archivo.
# Uso, desde la carpeta del proyecto (necesita matplotlib):
#   python3 docs/graficas_etapa4.py <registro.csv> <salida.png> "<título>"
import csv
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

TINTA, TINTA2, APAGADO, REJILLA, BASE, FONDO = "#0b0b0b", "#52514e", "#898781", "#e1e0d9", "#c3c2b7", "#fcfcfb"
SERIE = ["#2a78d6", "#eb6834", "#1baf7a", "#eda100"]  # paleta categórica validada (Etapa 3), en orden fijo
TERMICO = ["ninguno", "leve", "moderado", "severo", "crítico", "emergencia", "apagado"]

plt.rcParams.update({
    "font.family": "sans-serif", "font.size": 10, "figure.facecolor": FONDO, "axes.facecolor": FONDO,
    "axes.edgecolor": BASE, "axes.labelcolor": TINTA2, "axes.titlecolor": TINTA, "axes.titlesize": 10.5,
    "xtick.color": APAGADO, "ytick.color": APAGADO, "xtick.labelcolor": TINTA2, "ytick.labelcolor": TINTA2,
    "axes.grid": True, "grid.color": REJILLA, "grid.linewidth": 0.8, "axes.spines.top": False,
    "axes.spines.right": False, "legend.frameon": False, "legend.labelcolor": TINTA2,
})

registro, salida, titulo = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
filas = []
for f in csv.DictReader(registro.open(encoding="utf-8")):
    # Pausas (benchmark, app en segundo plano): una fila vacía corta las líneas en lugar de unir los extremos.
    if filas and float(f["t_s"]) - float(filas[-1]["t_s"]) > 3:
        filas.append({**{k: "nan" for k in f}, "pipeline": f["pipeline"], "estado_termico": filas[-1]["estado_termico"],
                      "t_s": str(float(filas[-1]["t_s"]) + 1)})
    filas.append(f)
t = [float(f["t_s"]) / 60 for f in filas]
fps = [float(f["fps_pantalla"]) for f in filas]
nativo = [float(f["nativo_ms"]) for f in filas]
extremo = [float(f["extremo_a_extremo_ms"]) for f in filas]
termico = [int(f["estado_termico"]) for f in filas]
bateria = [float(f["bateria_c"]) for f in filas if f["bateria_c"] != "nan"]
pipelines = sorted({f["pipeline"] for f in filas})
con_cpu = "cpu_nucleo_pct" in filas[0]  # los registros de la Etapa 5 traen el % de CPU del proceso

# Un panel por magnitud, con el mismo eje de tiempo y su propia escala (nunca dos escalas en un mismo panel).
alturas = [1, 1.2, 0.8] + ([0.9] if con_cpu else [])
fig, ejes = plt.subplots(len(alturas), 1, figsize=(10, 2.4 * len(alturas)), sharex=True,
                         gridspec_kw={"height_ratios": alturas})
a1, a2, a3 = ejes[:3]
a1.plot(t, fps, color=SERIE[0], linewidth=2)
a1.set_ylabel("FPS en pantalla")
a1.set_ylim(0, max(v for v in fps if v == v) * 1.15)  # v == v descarta los NaN de las pausas
a1.set_title(titulo + " · pipeline: " + ", ".join(pipelines), loc="left")

a2.plot(t, extremo, color=SERIE[1], linewidth=2, label="extremo a extremo (cámara entrega → dibujado)")
a2.plot(t, nativo, color=SERIE[0], linewidth=2, label="nativo (C++: conversión + núcleo + vista)")
a2.set_ylabel("ms por fotograma")
a2.set_ylim(0, max(v for v in extremo if v == v) * 1.15)
a2.legend(loc="upper right", fontsize=8.5)

a3.step(t, termico, where="post", color=SERIE[2], linewidth=2, label="estado térmico de Android")
a3.set_yticks(range(0, max(3, max(termico) + 1)), TERMICO[:max(3, max(termico) + 1)])
a3.set_ylim(-0.3, max(2.5, max(termico) + 0.5))
if con_cpu:
    a4 = ejes[3]
    a4.plot(t, [float(f["cpu_nucleo_pct"]) for f in filas], color=SERIE[3], linewidth=2)
    a4.set_ylabel("CPU del proceso\n(% de un núcleo)")
    nucleos = int(float(filas[0]["nucleos"]))
    a4.set_ylim(0, 100 * nucleos)
    a4.set_title(f"100 % = un núcleo ocupado; máximo {100 * nucleos} % ({nucleos} núcleos)", loc="right", fontsize=9,
                 color=TINTA2)
ejes[-1].set_xlabel("minutos desde el primer fotograma")
a3.set_title("batería: %.1f → %.1f °C" % (bateria[0], bateria[-1]), loc="right", fontsize=9, color=TINTA2)
for eje in ejes:
    eje.tick_params(length=0)
fig.tight_layout()
fig.savefig(salida, dpi=150)
print("Gráfica en", salida)
