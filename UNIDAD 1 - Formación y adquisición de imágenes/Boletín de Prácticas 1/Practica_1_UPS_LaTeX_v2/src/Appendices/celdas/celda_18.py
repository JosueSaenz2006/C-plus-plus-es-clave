fig, ax = plt.subplots(1, 2, figsize=(8, 3.4), layout="constrained")
mapas = [h for _, h in resultados.values()]
vmin, vmax = np.min(mapas), np.max(mapas)  # misma escala de color
for eje, nombre, h_local in zip(ax, resultados, mapas):
    m = eje.imshow(h_local, cmap="viridis", vmin=vmin, vmax=vmax)
    eje.set_title(nombre)
plt.setp(ax, xlabel="columna [píxel]", ylabel="fila [píxel]")
fig.colorbar(m, ax=ax, label="entropía local [bits]", shrink=0.85)
plt.show()