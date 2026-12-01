# Explicación y descripción matemática — Fila A

Notación:
- p_c(i, j) es el valor guardado del canal c en la fila i y la columna j.
- La imagen tiene M = 480 filas y N = 640 columnas.
- Todos los valores son enteros de 8 bits (0–255).

## Por qué cada operación, según lo visto en clase

| Etapa | Qué hace el código | Base en clase | Evidencia |
|---|---|---|---|
| Diagnóstico | histograma por conteo de cada canal | Ej-4, l.51–57 y 70–74 (conteo y `line`) | `histograma_0/1/2.png` |
| Recorrido | doble `for` con i = fila, j = columna; `at<Vec3b>` y `at<uchar>` | Ej-2, l.60 y 73–80 | — |
| Canal 0 | negativo `255 − p` | Ej-3, l.93 | `ordenes.png` |
| Ruido | `medianBlur` 3×3, usada solo en los impulsos | Ej-5, l.123; Ej-9, l.133 (ahí con 5×5) | `histograma_0.png` |
| Canal 1 | rotación inversa con desplazamientos, recorriendo píxeles | la exige el enunciado; desplazamientos de C++ (I) | `rotaciones.png` |
| Canal 2 | expansión lineal de [a, b] a [0, 255] | transformación puntual de U2 (I) | `histograma_2.png` |
| Orden | armar `Vec3b(azul, verde, rojo)` | Ej-3, l.97 (intercambio de canales con `Vec3b`) | `ordenes.png` |
| Comparación | lienzo con `copyTo(Rect)` y `putText` | Ej-9, l.121–128; Ej-4, l.76 | `rotaciones.png`, `ordenes.png` |

**I** = deducción razonada. Ningún ejemplo del docente rota bits ni expande un rango, así que en esas dos etapas se usan desplazamientos y aritmética básica de C++. No se usa ninguna técnica de U3 ni U4.

## Fórmulas

**1. Histograma y rango.**
- Conteo: $H_c(v) = \#\{(i,j) : p_c(i,j) = v\}$.
- Rango del canal 2: $a = \min\{v : H_2(v) > 0\} = 92$ y $b = \max\{v : H_2(v) > 0\} = 161$.

**2. Rotación del canal 1.**
- El firmware rotó k bits a la izquierda: $p_1 = \mathrm{rotl}_k(B) = ((B \ll k) \,|\, (B \gg (8-k)))\ \&\ 255$.
- La inversa rota k bits a la derecha: $B = \mathrm{rotr}_k(p_1) = ((p_1 \gg k) \,|\, (p_1 \ll (8-k)))\ \&\ 255$.
  - Dicho de otra forma: $\lfloor p_1 / 2^k \rfloor + (p_1 \bmod 2^k)\cdot 2^{8-k}$.
- El `& 255` borra los bits que, al desplazar a la izquierda dentro de un `int`, quedan por encima del bit 7.
- Para elegir k se mide la continuidad, porque una foto natural cambia poco entre píxeles vecinos:
  $$D(k) = \frac{1}{M(N-1)} \sum_{i}\sum_{j \ge 1} \bigl|\mathrm{rotr}_k(p_1)(i,j) - \mathrm{rotr}_k(p_1)(i,j-1)\bigr|$$
  Se toma $k^* = \arg\min_k D(k) = 5$, con D(5) = 9,05 frente a D(4) = 28,94.
- En 8 bits, rotar 5 a la izquierda equivale a rotar 3 a la derecha. Por eso los datos no distinguen la dirección: solo la clase de equivalencia.

**3. Inversión y ruido del canal 0.**
$$R(i,j) = \begin{cases} 255 - p_0(i,j) & \text{si } p_0(i,j) \notin \{0, 255\} \\ 255 - \mathrm{med}_{3\times3}(p_0)(i,j) & \text{si } p_0(i,j) \in \{0, 255\} \end{cases}$$
Da igual filtrar antes o después de invertir, porque $\mathrm{med}(255 - x) = 255 - \mathrm{med}(x)$.

**4. Expansión del canal 2.**
- El firmware comprimió así: $p_2 = \mathrm{round}\bigl(a + G\,(b-a)/255\bigr)$.
- La inversa es $G = \mathrm{round}\bigl(255\,(p_2 - a)/(b - a)\bigr) = \mathrm{round}\bigl(255\,(p_2 - 92)/69\bigr)$.
- Es una estimación: cada nivel guardado corresponde a unos 255/69 ≈ 3,7 niveles originales.

**5. Imagen restaurada (orden B, G, R).**
$$I(i,j) = \bigl(\mathrm{rotr}_5(p_1),\ \mathrm{round}(255\,(p_2 - 92)/69),\ R(i,j)\bigr)$$
De las 6 permutaciones de $(R, B, G)$ que hay en `ordenes.png`, esta es la única con colores naturales.
