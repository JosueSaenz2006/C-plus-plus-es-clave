niveles = np.arange(256, dtype=np.uint8).reshape(16, 16)
assert np.isclose(shannon_entropy(np.zeros_like(niveles)), 0)
assert np.isclose(shannon_entropy(niveles % 2 * 255), 1)
assert np.isclose(shannon_entropy(niveles), 8)
plana, h_plana = transformar(np.zeros_like(amplitud), RADIO, SEMILLA)
assert np.all(plana == 128) and np.allclose(h_plana, 0)

huella = disk(RADIO).astype(bool)
vecinos = ruidosa[54:75, 54:75][huella]  # disco centrado en (64, 64)
_, conteos = np.unique(vecinos, return_counts=True)
p = conteos / conteos.sum()
h_manual = -np.sum(p * np.log2(p))
assert np.isclose(mapa[64, 64], h_manual)
esquina = ruidosa[:11, :11][huella[10:, 10:]]  # cuarto de disco válido
assert np.isclose(mapa[0, 0], shannon_entropy(esquina))

for nombre, a in escenarios.items():
    imagen, h_local = resultados[nombre]
    assert imagen.dtype == np.uint8 and h_local.dtype.kind == "f"
    assert imagen.min() >= 113 and imagen.max() <= 142
    assert np.all((0 <= h_local) & (h_local <= 8))  # excluye NaN e inf
    otra_imagen, otro_h = transformar(a, RADIO, SEMILLA)
    assert np.array_equal(imagen, otra_imagen)
    assert np.array_equal(h_local, otro_h)

# El ejemplo de scikit-image pasa a uint8 antes de sumar 128; ese orden
# depende de cómo NumPy convierte negativos a uint8 (en x86 es modular).
u = np.random.default_rng(SEMILLA).random(amplitud.shape)
referencia = (amplitud*u - 0.5*amplitud).astype(np.uint8) + 128
assert np.array_equal(ruidosa, referencia)
ordenada = np.sort(ruidosa, axis=None)  # mismos píxeles, sin posiciones
assert np.isclose(shannon_entropy(ruidosa), shannon_entropy(ordenada))
control = resultados["Control 28/28"][0]
assert np.array_equal(ruidosa[~objeto], control[~objeto])
print("Comprobaciones superadas: 0/1/8 bits, constante, vecindades")
print("interior y esquina, tipos, rangos, finitud, reproducibilidad,")
print("equivalencia y permutación global.")
print(f"H manual en (64,64): {h_manual:.9f} bits")