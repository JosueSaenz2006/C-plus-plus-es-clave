"""Convierte el cuaderno ejecutado en el cuerpo LaTeX del informe (informe/cuaderno)."""
from pathlib import Path
import base64
import re

import nbformat
import pypandoc

RAIZ = Path(__file__).resolve().parent
SAL = RAIZ / "cuaderno"
# '#' título del cuaderno; '##' secciones y '###' subsecciones, ya numeradas.
NIVEL = {"section": "section", "subsection": "section", "subsubsection": "subsection"}


def titulo(m):
    nivel, texto = NIVEL[m[1]], m[2]
    indice = "" if m[1] == "section" else f"\\addcontentsline{{toc}}{{{nivel}}}{{{texto}}}"
    return f"\\{nivel}*{{{texto}}}{indice}"


def latex(md):
    """Markdown -> LaTeX con pandoc; los nombres de código pueden partirse en . y _."""
    tex = pypandoc.convert_text(md, "latex", format="markdown+tex_math_dollars",
                                extra_args=["--wrap=none"])
    tex = re.sub(r"\\texttt\{[^}]*\}", lambda m: m[0].replace(".", ".\\allowbreak{}")
                 .replace("\\_", "\\_\\allowbreak{}"), tex)
    return re.sub(r"\\(section|subsection|subsubsection)\{(.*?)\}", titulo, tex)


def escribir(nombre, texto):
    (SAL / nombre).write_text(texto)
    return f"cuaderno/{nombre}"


nb = nbformat.read(RAIZ.parent / "Practica_1_Entropia_UPS.ipynb", as_version=4)
SAL.mkdir(exist_ok=True)
partes, figuras, salidas = [], 0, 0
for i, celda in enumerate(nb.cells, 1):
    if celda.cell_type == "markdown":
        partes.append(f"\\input{{{escribir(f'celda_{i:02d}.tex', latex(celda.source))}}}")
        continue
    n = celda.execution_count
    partes.append(f"\\rotulo{{Entrada [{n}]}}\n\\entrada{{{escribir(f'celda_{i:02d}.py', celda.source)}}}")
    juntas = []  # el kernel puede partir una misma salida en varios trozos
    for o in celda.outputs:
        if (juntas and o.output_type == juntas[-1].output_type == "stream"
                and o.name == juntas[-1].name):
            juntas[-1].text += o.text
        else:
            juntas.append(o)
    for j, salida in enumerate(juntas, 1):
        salidas += 1
        datos = salida.get("data", {})
        if salida.output_type == "stream" and salida.name == "stdout":
            ruta = escribir(f"salida_{i:02d}_{j}.txt", salida.text)
            partes.append(f"\\noindent\\textit{{Salida [{n}].}}\\par\\nobreak\n\\salidatexto{{{ruta}}}")
        elif "image/png" in datos:
            figuras += 1
            png = f"cuaderno/figura_{figuras}.png"
            (RAIZ / png).write_bytes(base64.b64decode(datos["image/png"]))
            partes.append("\\begin{figure}[H]\n\\centering\n"
                          f"\\includegraphics[width=\\linewidth]{{{png}}}\n"
                          f"\\caption{{{celda.metadata['leyenda']} Salida de la entrada [{n}].}}\n"
                          "\\end{figure}")
        else:
            raise ValueError(f"Salida sin representación: celda {i}, salida {j}")

(SAL / "cuaderno.tex").write_text("\n\n".join(partes) + "\n")
codigo = [c for c in nb.cells if c.cell_type == "code"]
assert all(c.execution_count == k for k, c in enumerate(codigo, 1)), "cuaderno sin ejecutar en orden"
print(f"Cuaderno: {len(nb.cells)} celdas, {len(codigo)} de código, {salidas} salidas, {figuras} figuras")
