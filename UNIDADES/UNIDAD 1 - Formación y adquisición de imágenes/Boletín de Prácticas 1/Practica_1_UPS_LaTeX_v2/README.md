# Práctica 1 · Entropía local · UPS — versión 2

## Entrega

- `entrega/Practica_1_Entropia_UPS.pdf`: PDF único para AVAC. Contiene el informe y, en el anexo A, el cuaderno completo (23 celdas, 8 entradas de código y 10 salidas).
- `entrega/Practica_1_Entropia_UPS.ipynb`: cuaderno ejecutado.
- `entrega/requirements.txt`: versiones con las que se ejecutó el cuaderno.

## Proyecto LaTeX

- `src/main.tex`: documento principal (clase IEEEtran, portada UPS). Los datos de la portada están en `src/datos.tex`.
- `src/Sections/`: secciones del informe.
- `src/Appendices/` e `src/Images/notebook_figura_*.png`: anexo generado desde el cuaderno. Conviene modificar el `.ipynb` y regenerar, no editarlos a mano.

Regenerar el anexo, en un entorno virtual con `tools/requirements_exportacion.txt`:

```bash
python tools/exportar_anexo.py
```

Compilar con XeLaTeX, ya que las fuentes TeX Gyre requieren `fontspec`:

```bash
cd src
tectonic --bundle https://data1b.fullyjustified.net/tlextras-2022.0r0.tar main.tex
```

Con TeX Live también sirve `latexmk -xelatex main.tex`. El PDF entregado se compiló con Tectonic 0.17.0.
