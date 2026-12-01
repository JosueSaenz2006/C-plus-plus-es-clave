a = np.full((128, 128), 28, np.uint8)
a[32:96, 32:96] = 30
u = np.random.default_rng(SEMILLA).random(a.shape)
ruido = (128 + np.trunc(a * u - a / 2)).astype(np.uint8)
mapa = entropy(ruido, disk(10))
fig, ax = plt.subplots(1, 3, figsize=(8, 2.8), layout="constrained")
titulos = ("Objeto", "Imagen con ruido", "Entropía local")
for eje, z, titulo in zip(ax, (a, ruido, mapa), titulos):
    eje.imshow(z, cmap="viridis" if z is mapa else "gray")
    eje.set_title(titulo)
plt.show()
print(f"H global: {shannon_entropy(ruido):.3f} bits | H local media: "
      f"centro {mapa[42:86, 42:86].mean():.3f}, "
      f"fondo {mapa[10:22, 10:118].mean():.3f}")