"""Regenera el anexo LaTeX (src/Appendices) a partir del cuaderno de la entrega."""
from pathlib import Path
import base64
import re

import nbformat
import pypandoc

RAIZ = Path(__file__).resolve().parents[1]
SRC = RAIZ / "src"
CELDAS = SRC / "Appendices" / "celdas"
LEYENDAS = {
    11: "Máscara de amplitud, imagen ruidosa y entropía local del escenario 28/30.",
    14: "Frecuencias relativas de intensidad del centro y del fondo.",
    18: "Mapas de entropía local del contraste y del control con escala común.",
}


def latex(md):
    """Markdown del cuaderno -> LaTeX, con los títulos sin numerar."""
    # --columns amplio: la tabla de resultados usa anchos naturales y no parte celdas.
    tex = pypandoc.convert_text(md, "latex", format="markdown+tex_math_dollars",
                                extra_args=["--wrap=none", "--columns=1000",
                                            "--shift-heading-level-by=1"])
    return re.sub(r"\\(subsection|subsubsection|paragraph)\{", r"\\\1*{", tex)


def escribir(nombre, texto):
    (CELDAS / nombre).write_text(texto)
    return f"Appendices/celdas/{nombre}"


nb = nbformat.read(RAIZ / "entrega" / "Practica_1_Entropia_UPS.ipynb", as_version=4)
CELDAS.mkdir(parents=True, exist_ok=True)
partes, figuras, salidas = [], 0, 0
for i, celda in enumerate(nb.cells, 1):
    if celda.cell_type == "markdown":
        ruta = escribir(f"celda_{i:02d}.tex", latex(celda.source))
        partes.append(f"\\celdanotebook{{{i}}}{{Texto}}\n\\input{{{ruta}}}")
        continue
    ruta = escribir(f"celda_{i:02d}.py", celda.source)  # código literal
    partes.append(f"\\celdanotebook{{{i}}}{{Código, entrada [{celda.execution_count}]}}"
                  f"\n\\entrada{{{ruta}}}")
    for j, salida in enumerate(celda.outputs, 1):
        salidas += 1
        datos = salida.get("data", {})
        if salida.output_type == "stream":
            ruta = escribir(f"salida_{i:02d}_{j}.txt", salida.text)
            partes.append(f"\\noindent\\textit{{Salida textual {j}.}}\\par\\nobreak\n"
                          f"\\salidatexto{{{ruta}}}")
        elif "image/png" in datos:
            figuras += 1
            png = f"Images/notebook_figura_{figuras}.png"
            (SRC / png).write_bytes(base64.b64decode(datos["image/png"]))
            partes.append("\\begin{figure}[H]\n\\centering\n"
                          f"\\includegraphics[width=\\linewidth]{{{png}}}\n"
                          f"\\caption{{{LEYENDAS[i]} Salida de la celda {i}.}}\n"
                          f"\\label{{fig:anexo_{i}_{j}}}\n\\end{{figure}}")
        elif "text/markdown" in datos:
            ruta = escribir(f"salida_{i:02d}_{j}.tex", latex(datos["text/markdown"]))
            partes.append(f"\\reservar{{8\\baselineskip}}\\noindent\\textit{{Salida tabular {j}.}}"
                          f"\\par\\nobreak\n{{\\small\\input{{{ruta}}}}}")
        else:
            raise ValueError(f"Salida sin representación: celda {i}, salida {j}")

(SRC / "Appendices" / "notebook.tex").write_text("\n\n".join(partes) + "\n")
codigo = sum(c.cell_type == "code" for c in nb.cells)
assert (len(nb.cells), codigo, salidas, figuras) == (23, 8, 10, 3)
print("Anexo: 23 celdas, 8 entradas de código, 10 salidas, 3 figuras")
