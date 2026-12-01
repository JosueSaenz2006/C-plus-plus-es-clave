SEMILLA = 2026
RADIO = 10
amplitud = np.full((128, 128), 28, dtype=np.uint8)
amplitud[32:96, 32:96] = 30
objeto = amplitud == 30
escenarios = {"Contraste 28/30": amplitud,
              "Control 28/28": np.full_like(amplitud, 28)}
print("Amplitud:", amplitud.shape, amplitud.dtype, "niveles =",
      np.unique(amplitud), "| área central =", objeto.sum())