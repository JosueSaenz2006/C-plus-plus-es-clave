ejemplos = [sel.index[sel.clase == c][0] for c in n.index]
fig, ax = plt.subplots(4, 4, figsize=(8, 8.4), layout="constrained")
for fila, i in zip(ax, ejemplos):
    for eje, x, nombre in zip(fila, estados(i), ESTADOS):
        eje.imshow(x)
        eje.set_title(f"{sel.clase[i]} · {nombre}\n"
                      "RGB %.2f | gris %.2f bits" % entropias(x))
i = ejemplos[1]
for eje, x in zip(ax[3], estados(i)):
    m = eje.imshow(entropy(img_as_ubyte(rgb2gray(x)), DISCO),
                   vmin=0, vmax=np.log2(DISCO.sum()))
    eje.set_title(f"Entropía local en gris ({sel.clase[i]})")
fig.colorbar(m, ax=ax[3], label="bits", shrink=0.8)
for eje in ax.flat:
    eje.axis("off")
plt.show()