#!/usr/bin/env python3
"""Ejecuta Practica_2_Parte3_Morfologia.ipynb, única fuente del experimento: regenera resultados/ (CSV y figuras) y
guarda el cuaderno con sus salidas. Equivale a: jupyter nbconvert --to notebook --execute --inplace <cuaderno>"""
import subprocess, sys
from pathlib import Path

cuaderno = Path(__file__).with_name("Practica_2_Parte3_Morfologia.ipynb")
subprocess.run([sys.executable, "-m", "nbconvert", "--to", "notebook", "--execute", "--inplace", str(cuaderno)],
               check=True)
