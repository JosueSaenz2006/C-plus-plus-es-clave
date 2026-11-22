# docs/diagrama_arquitectura.py
# Figura 1 del informe: arquitectura de la solución (escritorio y Android con el mismo núcleo C++).
# Reemplaza al diagrama Mermaid, que no se dibuja en una página Web 2.0 ni al exportar el informe.
# Uso, desde la carpeta del proyecto (necesita matplotlib):
#   python3 docs/diagrama_arquitectura.py
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch

TINTA, TINTA2, FONDO = "#0b0b0b", "#52514e", "#fcfcfb"
ESC, AND, NUC = "#2a78d6", "#eb6834", "#1baf7a"  # misma paleta categórica de las gráficas de las etapas
SALIDA = Path(__file__).resolve().parent.parent / "resultados" / "etapa6" / "fig01_arquitectura.png"

fig, ax = plt.subplots(figsize=(13, 7.2))
fig.patch.set_facecolor(FONDO)
ax.set_xlim(0, 13)
ax.set_ylim(0, 7.2)
ax.axis("off")


def caja(x, y, w, h, texto, color, negrita=False):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.02,rounding_size=0.12", facecolor=color + "1f",
                                edgecolor=color, linewidth=1.6))
    ax.text(x + w / 2, y + h / 2, texto, ha="center", va="center", fontsize=9.5, color=TINTA,
            fontweight="bold" if negrita else "normal", linespacing=1.35)
    return (x, y, w, h)


def flecha(a, b, texto="", lado_a="r", lado_b="l", estilo="-|>", discontinua=False, curva=0.0, dx=0.0, dy=0.12, va="bottom"):
    def punto(c, lado):
        x, y, w, h = c
        return {"r": (x + w, y + h / 2), "l": (x, y + h / 2), "t": (x + w / 2, y + h), "b": (x + w / 2, y)}[lado]
    p, q = punto(a, lado_a), punto(b, lado_b)
    ax.add_patch(FancyArrowPatch(p, q, arrowstyle=estilo, mutation_scale=13, color=TINTA2, linewidth=1.3,
                                 linestyle=(0, (4, 3)) if discontinua else "-",
                                 connectionstyle=f"arc3,rad={curva}", shrinkA=2, shrinkB=2))
    if texto:
        ax.text((p[0] + q[0]) / 2 + dx, (p[1] + q[1]) / 2 + dy, texto, ha="center", va=va, fontsize=8.5,
                color=TINTA2)


# Carriles de cada plataforma
for y0, alto, color, titulo in [(4.15, 2.9, ESC, "Escritorio · C++ y OpenCV 4.14 · RTX 3060 (OpenCL) e Intel Iris Xe (pantalla)"),
                               (0.15, 2.65, AND, "Android · interfaz en Java y procesamiento en C++ por JNI · APK arm64-v8a (teléfono) y x86_64 (emulador)")]:
    ax.add_patch(FancyBboxPatch((0.1, y0), 12.8, alto, boxstyle="round,pad=0.02,rounding_size=0.2",
                                facecolor="none", edgecolor=color, linewidth=1.0, linestyle=(0, (2, 3))))
    ax.text(0.3, y0 + alto - 0.28, titulo, fontsize=10.5, color=TINTA, fontweight="bold", va="center")

# Escritorio
cam = caja(0.35, 5.0, 2.0, 0.95, "Cámara o video\ncv::VideoCapture", ESC)
sel = caja(2.85, 5.0, 2.0, 0.95, "Barrita «OpenCL»\nelige el pipeline", ESC)
cpu = caja(5.55, 5.65, 2.55, 0.85, "EcoBocetoT<Mat>\nCPU: IPP y TBB", ESC)
gpu = caja(5.55, 4.4, 2.55, 0.95, "EcoBocetoT<UMat>\nT-API: OpenCL en la GPU\n(subida + núcleo + bajada a RAM)", ESC)
vtk = caja(8.95, 5.65, 3.7, 0.85, "Vista3D: cv::viz (VTK)\ntextura en un plano o un prisma que gira", ESC)
met = caja(8.95, 4.45, 3.7, 0.85, "Métricas en pantalla y tecla b\nms · FPS · RAM · CPU · GPU · VRAM", ESC)
flecha(cam, sel)
flecha(sel, cpu, "cv::Mat", lado_b="l", dx=-0.25, dy=0.22)
flecha(sel, gpu, "cv::UMat", lado_b="l", dx=-0.25, dy=-0.42)
flecha(cpu, vtk)
flecha(gpu, vtk, lado_b="l")
flecha(cpu, met, lado_b="l")
flecha(gpu, met, lado_b="l")

# Núcleo común
nucleo = caja(4.3, 3.05, 4.9, 0.85, "Núcleo común: EcoBoceto.cpp (un solo archivo)\nboceto con kernel DoG propio + 4 filtros + eco temporal", NUC, negrita=True)
flecha(nucleo, gpu, lado_a="t", lado_b="b", estilo="-", discontinua=True)
ax.text(6.95, 4.03, "plantilla EcoBocetoT<M> con M = Mat o UMat", fontsize=8.5, color=TINTA2, va="center")

# Android
c2 = caja(0.35, 0.95, 2.0, 1.1, "Camera2\nJavaCamera2View\n(hilo de la cámara)", AND)
act = caja(2.85, 0.95, 2.2, 1.1, "MainActivity\ncontroles, métricas\ny registro CSV", AND)
jni = caja(5.55, 0.95, 2.1, 1.1, "JNI\ndirección de cv::Mat\n+ int[17] parámetros", AND)
pa = caja(8.15, 0.95, 2.0, 1.1, "ProcesadorAndroid\nRGBA ↔ BGR\ny vistas", AND)
eco = caja(10.6, 0.95, 2.1, 1.1, "EcoBocetoT<Mat|UMat>\nOpenCL solo si el\nteléfono lo expone", AND)
flecha(c2, act)
flecha(act, jni)
flecha(jni, pa)
flecha(pa, eco)
flecha(eco, act, "resultado en RGBA (mismo cv::Mat)", lado_a="b", lado_b="b", curva=-0.08, dy=-0.36, va="top")
flecha(nucleo, eco, "mismo archivo, compilado con el NDK", lado_a="r", lado_b="t", estilo="-", discontinua=True,
       curva=-0.25, dx=1.05, dy=0.36)

fig.tight_layout(pad=0.4)
SALIDA.parent.mkdir(parents=True, exist_ok=True)
fig.savefig(SALIDA, dpi=150, facecolor=FONDO)
print("Diagrama en", SALIDA)
