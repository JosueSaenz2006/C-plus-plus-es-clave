# Bitácora de hipótesis — Fila A

Toda la evidencia sale de `make run` sobre `Saenz_Arias_Josue_Gabriel_A.png` (PNG 640×480; SHA-256 `d961827e…9f52f`). Los números están en `resultados.txt`.

## Resultado

| Canal guardado | Operación | Parámetro | Canal original |
|---|---|---|---|
| 0 | inversión, más ruido impulsivo | 255 − p; ruido corregido con mediana 3×3 | R |
| 1 | rotación circular de bits | k = 5 a la izquierda; se deshace con 5 a la derecha | B |
| 2 | compresión lineal del rango | [a, b] = [92, 161] | G |

La imagen restaurada es `restaurada.png`.

## Hipótesis

**H1. El ruido impulsivo está en el canal 0 → confirmada.**
- `histograma_0.png` muestra dos picos en los extremos: H(0) = 6294 y H(255) = 6177. Son 12471 píxeles, el 4,06 %.
- En el canal 1 solo hay 2 + 18 extremos; en el canal 2, ninguno.

**H2. El canal 2 sufrió la compresión → confirmada.**
- `histograma_2.png` ocupa solo [92, 161]: 70 niveles, sin ningún 0 ni 255.
- Los otros dos canales llegan de 0 a 255.

**H3. El canal 1 se deshace rotando 4 bits a la derecha → descartada.**
- En `rotaciones.png`, el panel k = 4 todavía tiene manchas en el cielo y en el césped.
- Su diferencia media entre vecinos es 28,94.

**H4. Se deshace rotando 5 bits a la derecha → confirmada.**
- El panel k = 5 es el único limpio.
- Tiene la menor diferencia media de las 8 rotaciones probadas: 9,05. Sin rotar da 82,44.

**H5. Mantener el orden guardado (0, 1, 2) después de deshacer cada operación → descartada.**
- En `ordenes.png`, el panel BGR = (0,1,2) tiene el césped magenta.

**H6. Orden BGR = (1, 2, 0) → confirmada.**
- De las 6 permutaciones de `ordenes.png`, es la única con césped verde, cielo azul y el perro negro con manchas marrón.

**H7. El canal 0 es el invertido → confirmada por descarte.**
- Cada canal sufrió una operación distinta: el canal 1 tiene la rotación (H4) y el canal 2 la compresión (H2), así que al canal 0 le queda la inversión.
- La permutación natural de H6 se obtiene invirtiendo ese canal.

## Límites
- La rotación y la inversión se deshacen sin pérdida. La compresión no: 256 niveles quedaron en 70, así que G se recupera con un error de hasta ±2 niveles.
- [92, 161] es el rango observado. El rango real del firmware podría ser un poco más ancho si la foto original no llegaba a 0 o a 255 en G; en los bordes hay solo 2 píxeles en 92 y 2 en 161.
- La mediana solo reemplaza los píxeles que valen 0 o 255. Un R original que valiera 0 o 255 también se trataría como ruido.
- Durante la revisión comprobé por fuera, con Python, que con la mediana 3×3 ningún impulso quedó en 0 o 255. Esa comprobación no es parte del programa.
