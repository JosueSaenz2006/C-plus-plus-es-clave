r = df.melt(["clase", "archivo", "estado"], ["RGB", "Gris"],
            var_name="espacio", value_name="H")
base = r.groupby(["espacio", "clase", "archivo"]).H.transform("first")
r["dH"] = r.H - base  # el primer estado de cada imagen es el original
resumen = (pd.concat([r, r.assign(clase="Todas")])
           .groupby(["espacio", "clase", "estado"], sort=False)
           .agg(media=("H", "mean"), desv=("H", "std"),
                dH=("dH", "mean"),
                sube=("dH", lambda s: 100 * (s > 0).mean())))
resumen.to_csv(RESULTADOS / "resumen.csv")
graficas = [RESULTADOS / "cajas.png", RESULTADOS / "perfiles.png"]
assert all(g.exists() for g in graficas)
print(resumen.round(3).to_string())