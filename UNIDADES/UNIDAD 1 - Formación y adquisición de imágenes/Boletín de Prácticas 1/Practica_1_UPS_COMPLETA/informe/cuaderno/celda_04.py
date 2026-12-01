import hashlib
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
import skimage
from skimage import io
from skimage.color import rgb2gray
from skimage.filters.rank import entropy
from skimage.measure import shannon_entropy
from skimage.morphology import disk
from skimage.util import img_as_ubyte, random_noise

SEMILLA, DISCO = 2026, disk(5)
DATOS, RESULTADOS = Path("datos"), Path("resultados")
RESULTADOS.mkdir(exist_ok=True)
ESTADOS = ["Original", "Leve", "Moderada", "Alta"]
COLORES = {"RGB": "tab:blue", "Gris": "tab:orange"}
plt.rcParams.update({"font.size": 8, "figure.dpi": 120})
print("NumPy", np.__version__, "| scikit-image", skimage.__version__,
      "| pandas", pd.__version__)