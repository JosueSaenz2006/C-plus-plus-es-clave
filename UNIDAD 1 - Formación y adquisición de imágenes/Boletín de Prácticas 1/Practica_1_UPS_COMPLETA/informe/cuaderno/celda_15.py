t0 = time.perf_counter()
with ThreadPoolExecutor() as ex:
    res = list(ex.map(procesar, sel.index))
print(f"{len(res)} imágenes x 4 estados:",
      f"{time.perf_counter() - t0:.0f} s")
df = pd.DataFrame(
    [(sel.clase[i], sel.archivo[i], e, *r)
     for i in sel.index for e, r in zip(ESTADOS, res[i])],
    columns=["clase", "archivo", "estado", "RGB", "Gris", "modificada"])
df.to_csv(RESULTADOS / "entropias.csv", index=False)