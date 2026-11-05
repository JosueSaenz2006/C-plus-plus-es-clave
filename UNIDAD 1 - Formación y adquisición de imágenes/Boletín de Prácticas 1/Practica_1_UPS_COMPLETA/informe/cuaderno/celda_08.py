man = pd.read_csv(DATOS / "manifiesto.csv")
sel = man[man.seleccionada].reset_index(drop=True)
rutas = [DATOS / c / f for c, f in zip(sel.clase, sel.archivo)]
sha = [hashlib.sha256(r.read_bytes()).hexdigest() for r in rutas]
assert sha == sel.sha256.tolist() and sel.sha256.is_unique
n = sel.clase.value_counts().sort_index()
assert len(n) >= 3 and n.eq(1000).all()
print(n.to_string())
motivos = man.motivo.str.split().str[0].value_counts()
print("Descartadas:", motivos.to_dict())