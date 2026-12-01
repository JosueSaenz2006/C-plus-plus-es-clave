fig, ax = plt.subplots(1, 3, figsize=(10.5, 3.5), layout="constrained")
ax[0].imshow(amplitud, cmap="gray", vmin=28, vmax=30)
ax[0].set_title("Object: amplitud 28/30")
ax[1].imshow(ruidosa, cmap="gray", vmin=114, vmax=142)
ax[1].set_title("Noisy image: gris uint8")
m = ax[2].imshow(mapa, cmap="viridis")
ax[2].set_title("Local entropy: radio 10")
fig.colorbar(m, ax=ax[2], label="bits", shrink=0.75)
plt.setp(ax, xlabel="columna [píxel]", ylabel="fila [píxel]")
plt.show()
print("Imagen:", ruidosa.shape, ruidosa.dtype,
      "rango observado =", (int(ruidosa.min()), int(ruidosa.max())))
print("Mapa:", mapa.shape, mapa.dtype,
      f"rango [bits] = ({mapa.min():.6f}, {mapa.max():.6f})")