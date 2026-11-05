def perturbar(img, rng):
    """Original y versiones leve, moderada y alta de una imagen RGB."""
    leve = img_as_ubyte(random_noise(img, var=0.05**2, rng=rng))
    moderada, alta = img.copy(), img.copy()
    y, x = rng.integers(0, 150 - 50, 2, endpoint=True)
    moderada[y:y + 50, x:x + 50] = 0  # Cutout negro de 50x50
    while True:  # origen y destino de 60x60 sin solaparse
        y0, x0, y1, x1 = rng.integers(0, 150 - 60, 4, endpoint=True)
        if max(abs(y0 - y1), abs(x0 - x1)) >= 60:
            break
    alta[y1:y1 + 60, x1:x1 + 60] = img[y0:y0 + 60, x0:x0 + 60]
    return img, leve, moderada, alta


def entropias(img):
    """Entropía local media [bits]: media por canal RGB y gris."""
    canales = [entropy(img[..., c], DISCO).mean() for c in range(3)]
    gris = entropy(img_as_ubyte(rgb2gray(img)), DISCO).mean()
    return np.mean(canales), gris


def estados(i):
    """Imagen i y sus perturbaciones, con semilla fija por imagen."""
    img = io.imread(rutas[i])
    assert img.shape == (150, 150, 3) and img.dtype == np.uint8
    return perturbar(img, np.random.default_rng([SEMILLA, i]))


def procesar(i):
    """Entropías de los 4 estados de la imagen i y marca de cambio."""
    x = estados(i)
    return [(*entropias(e), (e != x[0]).any()) for e in x]