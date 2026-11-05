centro_valido = np.zeros(amplitud.shape, dtype=bool)
centro_valido[42:86, 42:86] = True  # disco dentro del cuadrado [32:96]
fondo_valido = np.zeros(amplitud.shape, dtype=bool)
fondo_valido[10:118, 10:118] = True  # disco dentro de la imagen
fondo_valido[22:106, 22:106] = False  # ... y fuera del cuadrado

filas = ["| Escenario | H global [bits] | H local centro [bits] | "
         "H local fondo [bits] | Diferencia [bits] |",
         "|---|---:|---:|---:|---:|"]
for nombre, (imagen, h_local) in resultados.items():
    centro = h_local[centro_valido].mean()
    fondo = h_local[fondo_valido].mean()
    filas.append(f"| {nombre} | {shannon_entropy(imagen):.6f} | "
                 f"{centro:.6f} | {fondo:.6f} | {centro-fondo:+.6f} |")
display(Markdown("\n".join(filas)))
print("Píxeles evaluados: centro =", centro_valido.sum(),
      ", fondo =", fondo_valido.sum())