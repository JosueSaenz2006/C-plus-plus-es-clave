v = df[["RGB", "Gris"]].to_numpy()
hmax = np.log2(DISCO.sum())
assert len(df) == 4 * len(sel) and (v >= 0).all() and (v <= hmax).all()
assert (df.modificada == (df.estado != "Original")).all()
print(f"{len(df)} filas; entropías en [{v.min():.3f}, {v.max():.3f}] "
      f"bits (máximo {hmax:.3f})")