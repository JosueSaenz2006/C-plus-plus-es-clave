def transformar(amplitud, radio, semilla):
    """Amplitud uint8 2D -> imagen ruidosa y entropía local [bits]."""
    assert amplitud.dtype == np.uint8  # A en [0, 255] => I en [1, 255]
    u = np.random.default_rng(semilla).random(amplitud.shape)
    r = np.trunc(amplitud * u - amplitud / 2)
    ruidosa = (128 + r).astype(np.uint8)
    return ruidosa, entropy(ruidosa, disk(radio))


resultados = {nombre: transformar(a, RADIO, SEMILLA)
              for nombre, a in escenarios.items()}
ruidosa, mapa = resultados["Contraste 28/30"]