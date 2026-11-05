prueba = sel.groupby("clase").head(10).index
t0 = time.perf_counter()
serie = [procesar(i) for i in prueba]
t1 = time.perf_counter()
with ThreadPoolExecutor() as ex:
    hilos = list(ex.map(procesar, prueba))
t2 = time.perf_counter()
assert hilos == serie  # los hilos no cambian ningún resultado
print(f"{len(prueba)} imágenes: serie {t1 - t0:.1f} s, "
      f"hilos {t2 - t1:.1f} s (x{(t1 - t0) / (t2 - t1):.1f})")