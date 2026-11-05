fig, ax = plt.subplots(2, 3, figsize=(9, 5.4), sharey="row",
                       layout="constrained")
for j, clase in enumerate(n.index):
    d = df[df.clase == clase]
    for i, esp in enumerate(COLORES):
        t = d.pivot(index="archivo", columns="estado", values=esp)
        t = t.sort_values("Original")[ESTADOS]
        ax[i, j].set_prop_cycle(
            color=["black", "tab:green", "tab:red", "tab:purple"])
        lineas = ax[i, j].plot(t.to_numpy(), lw=0.7)
        lineas[0].set_zorder(3)  # la curva original, por encima
        ax[i, j].set_title(f"{clase} · {esp}")
for eje in ax[1]:
    eje.set_xlabel("imagen, en orden de entropía original")
for eje in ax[:, 0]:
    eje.set_ylabel("entropía local media [bits]")
fig.legend(ESTADOS, ncols=4, loc="outside upper center")
fig.savefig(RESULTADOS / "perfiles.png")
plt.show()