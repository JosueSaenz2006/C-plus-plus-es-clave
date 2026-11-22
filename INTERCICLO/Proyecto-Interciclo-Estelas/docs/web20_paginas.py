# docs/web20_paginas.py
# Divide el informe del paquete en las 9 páginas Web 2.0 de WEB20_ESTRUCTURA.md. No publica nada.
# Escribe ENTREGA_PARTE_I/web20/paginas/NN_*.md (enlaces relativos dentro del paquete) y
# web20/importar_notion.zip: las mismas páginas con sus imágenes en imagenes/, para importar Markdown en Notion
# (git ignora los .zip del paquete). Lo llama docs/preparar_paquete_parte1.py; también: python3 docs/web20_paginas.py
import re
import zipfile
from pathlib import Path

O = Path(__file__).resolve().parent.parent / "ENTREGA_PARTE_I"
DESTINO = O / "web20" / "paginas"
PAGINAS = [  # (archivo, título si la página no empieza con uno, partes del informe)
    ("01_inicio", None, ["cabecera", "Resumen", "Abstract", "1", "2", "3"]),
    ("02_diseno_del_efecto", "Diseño del efecto", ["4", "7", "7.1", "7.2", "7.3", "7.4"]),
    ("03_arquitectura", "Arquitectura e implementación", ["5", "6", "8", "8.1", "8.2"]),
    ("04_benchmark_cpu_opencl", "Benchmark CPU frente a OpenCL", ["9", "9.1", "9.2", "9.3", "9.4", "10"]),
    ("05_vista_3d_vtk", "Visualización 3D con VTK", ["8.3", "9.5"]),
    ("06_android_emulador", "Aplicación Android (validada solo en el emulador)", ["8.4", "9.6"]),
    ("07_video_blog", "Video-blog en inglés", []),
    ("08_pruebas_y_conclusiones", "Pruebas, limitaciones y conclusiones", ["9.7", "11", "12", "13"]),
    ("09_referencias_y_uso_de_ia", "Referencias y uso de IA", ["14", "Referencias", "Anexo A", "Anexo B", "Anexo C"]),
]
VIDEO = "El video está en producción y **todavía no existe**. Se incorporará aquí cuando esté grabado y revisado.\n"
ENLACE = re.compile(r"(!?)\[([^\]]*)\]\(([^)]+)\)")

texto = (O / "INFORME_PARTE_I.md").read_text(encoding="utf-8")
partes = re.split(r"^(?=#{2,3} )", texto, flags=re.M)
# La cabecera pierde la nota interna de estado (las líneas «> ...»): no es contenido para publicar.
bloques = {"cabecera": "\n".join(l for l in partes[0].splitlines() if not l.startswith(">")).strip() + "\n\n"}
for parte in partes[1:]:
    titulo = parte.splitlines()[0].lstrip("#").strip()
    m = re.match(r"(Anexo [A-Z]|\d+(?:\.\d+)?)\.?\s", titulo)
    bloques[m.group(1) if m else titulo.split()[0]] = parte.rstrip() + "\n\n"
usadas = [c for _, _, claves in PAGINAS for c in claves]
assert sorted(usadas) == sorted(bloques), set(bloques) ^ set(usadas)  # cada parte del informe, en una sola página

DESTINO.mkdir(parents=True, exist_ok=True)
for viejo in DESTINO.glob("*.md"):
    viejo.unlink()
rotos, imagenes = [], set()


def para_notion(m):
    imagen, etiqueta, destino = m.groups()
    if destino.startswith(("http://", "https://", "#")):
        return m.group(0)
    if imagen:
        imagenes.add(destino)
        return f"![{etiqueta}](imagenes/{Path(destino).name})"
    return etiqueta  # un enlace a un archivo local no sirve en la página publicada: queda el texto


with zipfile.ZipFile(O / "web20" / "importar_notion.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for nombre, titulo, claves in PAGINAS:
        cuerpo = "".join(bloques[c] for c in claves) or VIDEO
        if titulo:
            cuerpo = f"# {titulo}\n\n{cuerpo}"
        local = ENLACE.sub(lambda m: m.group(0) if m.group(3).startswith(("http://", "https://", "#"))
                           else f"{m.group(1)}[{m.group(2)}](../../{m.group(3)})", cuerpo)
        rotos += [f"{nombre}: {d}" for d in re.findall(r"\]\(\.\./\.\./([^)#]+)", local) if not (O / d).exists()]
        (DESTINO / f"{nombre}.md").write_text(local, encoding="utf-8")
        z.writestr(f"{nombre}.md", ENLACE.sub(para_notion, cuerpo))
    for destino in sorted(imagenes):
        z.write(O / destino, f"imagenes/{Path(destino).name}")
assert not rotos, rotos
print(f"Web 2.0: {len(PAGINAS)} páginas en web20/paginas/ y importar_notion.zip con {len(imagenes)} imágenes")
