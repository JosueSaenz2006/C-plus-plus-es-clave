fig, ax = plt.subplots(2, 2, figsize=(8, 6), sharey=True,
                       layout="constrained")
for eje, clase in zip(ax.flat, ["Todas", *n.index]):
    d = df if clase == "Todas" else df[df.clase == clase]
    for k, (esp, color) in enumerate(COLORES.items()):
        eje.boxplot([d[d.estado == e][esp] for e in ESTADOS],
                    positions=np.arange(4) + 0.36 * k - 0.18,
                    widths=0.3, patch_artist=True,
                    boxprops={"facecolor": color},
                    medianprops={"color": "black"},
                    flierprops={"markersize": 2})
    eje.set(title=clase, xticks=range(4), xticklabels=ESTADOS)
for eje in ax[:, 0]:
    eje.set_ylabel("entropía local media [bits]")
cajas = [plt.Rectangle((0, 0), 1, 1, fc=c) for c in COLORES.values()]
fig.legend(cajas, ["RGB (media por canal)", "Gris"], ncols=2,
           loc="outside upper center")
fig.savefig(RESULTADOS / "cajas.png")
plt.show()