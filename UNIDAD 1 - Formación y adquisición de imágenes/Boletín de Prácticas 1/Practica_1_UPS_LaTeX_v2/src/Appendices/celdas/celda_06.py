import sys
import numpy as np
import matplotlib
import matplotlib.pyplot as plt
import skimage
from IPython.display import Markdown, display
from skimage.filters.rank import entropy
from skimage.measure import shannon_entropy
from skimage.morphology import disk

plt.rcParams.update({"font.size": 10, "figure.dpi": 130})
print("Python", sys.version.split()[0], "| NumPy", np.__version__)
print("scikit-image", skimage.__version__,
      "| Matplotlib", matplotlib.__version__)