H = df[["RGB", "Gris"]].to_numpy().reshape(-1, 4, 2)  # imagen, estado
d = H - H[:, :1]  # cambio pareado frente al original
print("Cutout: cambio relativo", (d[:, 2] / H[:, 0]).mean(0).round(3),
      "| área ocluida", round(50**2 / 150**2, 3))
corr = [np.corrcoef(H[:, 0, k], d[:, 1, k])[0, 1] for k in (0, 1)]
print("Ruido: corr(H original, dH)", np.round(corr, 2))
print("Duplicación: |dH| medio", np.abs(d[:, 3]).mean(0).round(3))
sat = np.array([[np.isin(x, (0, 255)).mean()
                 for x in (im, img_as_ubyte(rgb2gray(im)))]
                for im in map(io.imread, rutas)])
for c in n.index:
    m = (sel.clase == c).to_numpy()
    print(f"{c}: valores en 0 o 255, RGB {sat[m, 0].mean():.1%}, "
          f"gris {sat[m, 1].mean():.1%}")
baja = (sel.clase == "forest").to_numpy() & (d[:, 1, 0] < 0)
resto = (sel.clase == "forest").to_numpy() & ~baja
print(f"forest con menos entropía RGB tras el ruido: {baja.sum()} "
      f"(saturación {sat[baja, 0].mean():.1%} frente a "
      f"{sat[resto, 0].mean():.1%})")
i = int(np.flatnonzero(d[:, 2, 0] > 0)[0])
x = estados(i)
caja = (x[2] == 0).all(-1) & (x[0] != 0).any(-1)
previa = entropy(img_as_ubyte(rgb2gray(x[0])), DISCO)[caja].mean()
print(f"Cutout que no disminuye: {sel.clase[i]} {sel.archivo[i]}, "
      f"entropía previa en el cuadrado {previa:.2f} bits")