p_centro, p_fondo = (np.bincount(ruidosa[m], minlength=256) / m.sum()
                     for m in (objeto, ~objeto))
fig, ax = plt.subplots(figsize=(8, 3), layout="constrained")
ax.plot(p_centro, "o-", label="Centro: amplitud 30")
ax.plot(p_fondo, "s--", label="Fondo: amplitud 28")
ax.set(xlim=(112, 144), xlabel="intensidad [0–255]",
       ylabel="frecuencia relativa",
       title="Distribuciones empíricas de intensidad")
ax.legend()
ax.grid(alpha=0.2)
plt.show()
for a in (28, 30):
    print(f"H teórica para amplitud {a}: {np.log2(a) - 2/a:.6f} bits")