# Evaluación Práctica Unidad 2: dos imágenes intercaladas píxel a píxel

Visión por Computador · Universidad Politécnica Salesiana · Ejercicio de preparación con el material del docente (`archivos/practica.zip`).
Estudiante: ______________________ · Fecha: ____________

> Modelo del PDF que pide el enunciado: código en C++, imágenes reveladas, palabra y número de cada archivo, explicación, descripción matemática, bitácora y declaración de uso de IA. Todas las cifras salen de [`resultados/consola.txt`](resultados/consola.txt), la salida real de `vision.bin` (CachyOS, g++ 16.2.1, OpenCV 5.0.0).

## 1. Resultados

| Archivo | Tamaño | Patrón detectado (evidencia D) | Palabra | Número | Componente del número |
|---|---|---|---|---|---|
| `practica_1.png` | 720×160 | columnas, `j % 2` (D = 100.00) | **PIXEL** | **4817** | S (HSV) |
| `practica_2.png` | 360×320 | filas, `i % 2` (D = 99.99) | **CANNY** | **2093** | S (HSV) |
| `practica_3.png` | 720×160 | ajedrez, `(i+j) % 2` (D = 99.99) | **SOBEL** | **7365** | S (HSV) |

La palabra y el número se leyeron visualmente (no se usa OCR). Cada lienzo muestra la palabra ecualizada, la palabra binarizada, el componente S filtrado y el número binarizado:

| practica_1 | practica_2 | practica_3 |
|---|---|---|
| ![](resultados/practica_1/lienzo.png) | ![](resultados/practica_2/lienzo.png) | ![](resultados/practica_3/lienzo.png) |

## 2. Compilación y ejecución

```sh
cd codigo
mkdir -p build && cd build
cmake .. && make
./vision.bin                 # procesa los 3 archivos de ../../archivos/practica/
./vision.bin otra.png        # cualquier otro archivo, sin modificar el código
./prueba.bin                 # autoprueba con imágenes sintéticas (opcional)
```

A mano, sin CMake: `g++ -std=c++17 Principal.cpp $(pkg-config --cflags --libs opencv5) -o vision.bin` (en Fish: `(pkg-config --cflags --libs opencv5 | string split -n " ")`).
Las ventanas se cierran con cualquier tecla (`waitKey(0)`). Los resultados quedan en `resultados/<archivo>/`.

## 3. Algoritmo y explicación según lo visto en clase

| Paso | Operación | Por qué se eligió | Ejemplo del docente |
|---|---|---|---|
| 1 | `imread(ruta)` → `CV_8UC3` | Sin bandera, la imagen se carga a color (B, G, R). | Ej-1 |
| 2 | Recorrido doble `for` con `at<Vec3b>(i,j)` y el operador `%` | Para cada patrón candidato se cuenta qué porcentaje de píxeles de cada grupo es gris (B = G = R). La palabra es gris y el número es de color, así que el patrón correcto deja un grupo ≈100 % gris y el otro ≈0 %. | Ej-2 (recorrido), Ej-3 (condición por píxel) |
| 3 | Separación por recorrido | Cada píxel se copia a la imagen de su grupo en la posición compactada. Las dos imágenes ocultas resultan de 360×160. | Ej-2 |
| 4 | `GaussianBlur` 5×5, σ = 1.73 | La palabra está solo ≈3 niveles sobre el fondo (118 → 121) y el ruido reparte los píxeles entre los niveles 113 y 125. Promediar la vecindad reduce el ruido y deja un histograma bimodal. | Ej-6 (mismos parámetros) |
| 5 | `threshold` con Otsu + negativo | Otsu elige el umbral que mejor separa las dos modas. Si el blanco ocupa más de la mitad, se aplica `255 - r` para dejar el texto blanco. | Ej-3 (binarización), negativo (U1/U2) |
| 6 | `equalizeHist` (solo para mostrar) | Estira el contraste y la palabra se vuelve visible al ojo, pero conserva el grano (ver bitácora). | Ej-4 |
| 7 | `medianBlur` 5×5 sobre la imagen de color | El número tiene ruido impulsivo (valores 0 y 255 en un canal). La mediana lo elimina sin promediar los valores extremos. | Ej-9 (sal y pimienta, `medianBlur(...,5)`) |
| 8 | `cvtColor(BGR2HSV)` + `split` + `meanStdDev` | Se comparan los 6 componentes B, G, R, H, S y V. El número está en el que más varía después de filtrar, que es S. | Ej-3 (HSV) |
| 9 | Otsu + negativo | Igual que en el paso 5, sobre el componente elegido. | Ej-3 |

El patrón y el componente del número se deciden con cálculos sobre la imagen, nunca por el nombre del archivo, y los resultados no están escritos a mano en el código. No se usa OCR, `findContours`, `connectedComponents` ni técnicas de las unidades 3 y 4 (comprobado con `grep` sobre `Principal.cpp`).

## 4. Descripción matemática

Sea $I$ la imagen de $M$ filas y $N$ columnas, con fila $i$, columna $j$ y píxel $I(i,j) = (B, G, R)$.

**Patrón (grupo de cada píxel).** Para los tres candidatos:

$$g_1(i,j) = j \bmod 2, \qquad g_2(i,j) = i \bmod 2, \qquad g_3(i,j) = (i+j) \bmod 2$$

**Evidencia numérica.** Con $\gamma(i,j) = 1$ si $B = G = R$ (y 0 en otro caso), para cada grupo $k \in \{0, 1\}$:

$$P_k = 100 \cdot \frac{\sum_{g(i,j)=k} \gamma(i,j)}{\#\{(i,j) : g(i,j)=k\}}, \qquad D = |P_0 - P_1|$$

Se elige el patrón con mayor $D$, y el grupo gris es $k^* = \arg\max_k P_k$. Con un patrón equivocado, cada grupo contiene mitad píxeles de la palabra y mitad del número. Por ejemplo, en `practica_1` (columnas), una fila par contiene columnas pares (grises) e impares (color). Por eso $P_0 \approx P_1 \approx 50\,\%$ y $D \approx 0$. Con el patrón correcto, $D \approx 100$.

**Separación (compactación).** Para filas: $A(\lfloor i/2 \rfloor, j) = I(i,j)$. Para columnas y ajedrez: $A(i, \lfloor j/2 \rfloor) = I(i,j)$, porque cada fila conserva la mitad de sus píxeles. El píxel va a la palabra si $g(i,j) = k^*$ (se guarda un canal, ya que $B = G = R$) y al número en caso contrario. Tamaño: $\lceil M/2 \rceil \times N$ para filas y $M \times \lceil N/2 \rceil$ para los otros dos patrones.

**Suavizado gaussiano** (convolución, como en la hoja *Ejemplo-Padding* del docente):

$$S(i,j) = \sum_{m=-2}^{2} \sum_{n=-2}^{2} w(m,n)\, A(i+m, j+n), \qquad w(m,n) = \frac{e^{-(m^2+n^2)/(2\sigma^2)}}{\sum e^{-(m^2+n^2)/(2\sigma^2)}}, \ \sigma = 1.73$$

Promediar $n$ píxeles con ruido independiente divide su desviación por aproximadamente $\sqrt{n_{\text{ef}}}$. Por eso las modas 118 y 121 dejan de solaparse.

**Mediana 5×5**, por canal: $C'(i,j) = \operatorname{mediana}\{C(i+m, j+n) : |m|, |n| \le 2\}$. Un impulso solo sobrevive si ocupa al menos 13 de los 25 vecinos.

**HSV de OpenCV (8 bits):** $V = \max(R,G,B)$, $S = 255\,\dfrac{V - \min(R,G,B)}{V}$, y $H$ el ángulo del tono dividido entre 2 (rango 0–180). Verificación con los histogramas que imprime el programa tras la mediana (`practica_1`): B = 150 en los 57 600 píxeles; G = 139 (51 691, fondo) y 136 (5 909, número); R = 117 (50 403, fondo) y 108 (5 917, número):

| | B, G, R | V | S | H |
|---|---|---|---|---|
| Fondo | 150, 139, 117 | 150 | $255 \cdot 33/150 = 56.1 \to 56$ | $\tfrac{1}{2}\left(240 + 60\,\tfrac{117-139}{33}\right) = 100$ |
| Número | 150, 136, 108 | 150 | $255 \cdot 42/150 = 71.4 \to 71$ | $\tfrac{1}{2}\left(240 + 60\,\tfrac{108-136}{42}\right) = 100$ |

H y V son iguales en fondo y número, y solo cambia S (56 → 71). El número está en un único componente de color: la saturación.

**Selección del componente:** $\sigma_c = \sqrt{\tfrac{1}{n} \sum (x - \mu_c)^2}$ y $c^* = \arg\max_c \sigma_c$ tras la mediana.

**Otsu:** $T^* = \arg\max_T\ \omega_0(T)\,\omega_1(T)\,[\mu_0(T) - \mu_1(T)]^2$ y $b(i,j) = 255$ si $x(i,j) > T^*$, 0 en otro caso. En los tres archivos coincide con el punto medio entre las dos modas: palabra $T = 119$ (modas 118 y 121) y número $T = 56$ (modas 56 y 71, sin niveles intermedios).

**Negativo (polaridad):** si $\#\{b = 255\} > MN/2$, entonces $b' = 255 - b$.

**Ecualización** (solo visual): $s_k = \operatorname{round}\big(255 \cdot \mathrm{CDF}(k)\big)$.

## 5. Bitácora de hipótesis

**H1. ¿Qué patrón de intercalado tiene cada archivo?** Se probaron columnas, filas y ajedrez con el porcentaje de grises por grupo:

| Archivo | Columnas (g0 / g1 / D) | Filas (g0 / g1 / D) | Ajedrez (g0 / g1 / D) | Conclusión |
|---|---|---|---|---|
| practica_1 | **100.00 / 0.00 / 100.00** | 50.00 / 50.00 / 0.00 | 50.00 / 50.00 / 0.00 | columnas (las otras dos se descartan) |
| practica_2 | 50.00 / 50.01 / 0.01 | **100.00 / 0.01 / 99.99** | 50.01 / 50.00 / 0.01 | filas |
| practica_3 | 50.01 / 50.00 / 0.00 | 50.00 / 50.01 / 0.00 | **100.00 / 0.01 / 99.99** | ajedrez |

Las medias de los grupos son una segunda evidencia independiente: con el patrón correcto valen 118.3 (palabra) y 134.3–134.5 (número); con los incorrectos, 126.3 y 126.3. El patrón cambia entre archivos, como dice el enunciado. Imagen que lo confirma (`practica_1`): solo `hipotesis_1` muestra la palabra.

| `hipotesis_1.png` (columnas, aceptada) | `hipotesis_2.png` (filas, descartada) | `hipotesis_3.png` (ajedrez, descartada) |
|---|---|---|
| ![](resultados/practica_1/hipotesis_1.png) | ![](resultados/practica_1/hipotesis_2.png) | ![](resultados/practica_1/hipotesis_3.png) |

**H2. ¿Basta con ecualizar, o con umbralizar directamente, para revelar la palabra?** *Descartada como resultado final.* El histograma de la palabra separada tiene una moda en 118 (30 962 píxeles en `practica_1`) y un hombro en 121 (3 364), solapados por el ruido. La ecualización hace legible la palabra, pero con grano. El umbral sin suavizar deja muchos puntos blancos sueltos en el fondo (imagen central). *Hipótesis aceptada:* tras Gauss 5×5 el histograma queda bimodal (118: 50 292 y 121: 3 930) y Otsu corta en T = 119 sin ruido.

| `palabra_ecualizada.png` | `palabra_sin_suavizar.png` (descartada) | `palabra.png` (Gauss + Otsu) |
|---|---|---|
| ![](resultados/practica_1/palabra_ecualizada.png) | ![](resultados/practica_1/palabra_sin_suavizar.png) | ![](resultados/practica_1/palabra.png) |

| `histograma_palabra.png` (separada) | `histograma_palabra_suave.png` (Gauss 5×5, T = 119) |
|---|---|
| ![](resultados/practica_1/histograma_palabra.png) | ![](resultados/practica_1/histograma_palabra_suave.png) |

**H3. ¿El número está en un único canal BGR?** *Descartada.* Tras la mediana, B es constante (σ = 0.00), pero el número aparece a la vez en G (σ = 0.91: fondo 139, número 136) y en R (σ = 2.74: fondo 117, número 108). Son dos canales, lo que contradice "un solo componente". *Hipótesis refinada y aceptada:* en HSV el número está solo en S (σ = 4.58: fondo 56, número 71). V es constante (150) y H vale 100 en todos los píxeles salvo 118 de borde (σ = 0.11). La tabla de la sección 4 lo confirma.

| `componente_B.png` | `componente_G.png` | `componente_R.png` |
|---|---|---|
| ![](resultados/practica_1/componente_B.png) | ![](resultados/practica_1/componente_G.png) | ![](resultados/practica_1/componente_R.png) |
| **`componente_H.png`** | **`componente_S.png`** | **`componente_V.png`** |
| ![](resultados/practica_1/componente_H.png) | ![](resultados/practica_1/componente_S.png) | ![](resultados/practica_1/componente_V.png) |

**H4. ¿Se puede elegir el canal por su desviación sin filtrar?** *Descartada.* Sin la mediana, la desviación mide el ruido impulsivo y no el número. En `practica_1`, B no contiene el número (su σ cae de 32.10 a 0.00 al filtrar), pero tiene mayor σ que R (30.73). En `practica_3` ocurre lo mismo (B 32.09 frente a R 31.59). Umbralizar el componente sin filtrar da solo ruido. *Hipótesis aceptada:* aplicar la mediana 5×5 primero; los impulsos (S = 116, 138, 255…) desaparecen y quedan los niveles 54, 56 y 71.

| `numero_separado.png` | `numero_sin_mediana.png` (descartada) | `numero.png` (mediana + S + Otsu) |
|---|---|---|
| ![](resultados/practica_1/numero_separado.png) | ![](resultados/practica_1/numero_sin_mediana.png) | ![](resultados/practica_1/numero.png) |

| `histograma_numero.png` (S sin filtrar) | `histograma_numero_mediana.png` (S con mediana, T = 56) |
|---|---|
| ![](resultados/practica_1/histograma_numero.png) | ![](resultados/practica_1/histograma_numero_mediana.png) |

*Observación:* 1 280 píxeles (8 columnas × 160 filas, en el borde derecho) tienen R = 118 y S = 54, en vez de 117 y 56. Es un detalle de la imagen generada y no afecta: quedan en el fondo con cualquier umbral entre 56 y 70.

## 6. Matriz de cumplimiento (rúbrica)

| Criterio | Pts | Estado | Evidencia |
|---|---|---|---|
| Resultado correcto | 3 | Cumplido: palabra y número en los 3 archivos (verificación visual) | Sección 1 y `resultados/*/lienzo.png` |
| Código funcional y recorrido de píxeles | 3 | Cumplido: un solo programa sin cambios por archivo; patrón y separación por recorrido con `at<Vec3b>` | `Principal.cpp` (`detectarPatron`, `separar`), `consola.txt`; `prueba.bin` pasa 12/12 casos sintéticos |
| Bitácora de hipótesis | 2 | Cumplido: 4 hipótesis con imagen o histograma propios, varias descartadas | Sección 5 |
| Explicación según lo visto en clase | 1 | Cumplido: cada operación con su motivo y su ejemplo del docente | Sección 3 |
| Descripción matemática | 1 | Cumplido: fórmulas del patrón, la separación y cada operación | Sección 4 |
| Técnicas prohibidas | — | Ninguna: `grep` sin coincidencias de OCR, `findContours`, `connectedComponents` ni momentos/Hu (U3–U4) | `Principal.cpp` |
| Entrega en un solo PDF | — | **Pendiente (estudiante):** exportar este informe con el código a PDF y escribir su propia declaración de IA | — |

La nota la pone el docente; esta matriz solo comprueba cada criterio contra la evidencia generada.

## 7. Declaración de uso de IA

Durante la preparación se usó IA (Claude Opus 5.5 de Anthropic, mediante Claude Code) para analizar los ejemplos del docente, explorar las imágenes, escribir el programa y redactar este informe. Todas las cifras e imágenes se obtuvieron ejecutando el programa en el equipo del estudiante. En la evaluación real, el estudiante debe escribir su propia declaración según lo que efectivamente use.

## 8. Limitaciones

- Se prueban tres patrones (columnas, filas y ajedrez). Otro patrón exige añadir una línea en `grupo()` y su regla de compactación en `separar()`.
- El criterio supone que una de las dos imágenes ocultas es gris (B = G = R). Si ninguna lo fuera, el programa avisa (D < 50) y la diferencia de medias entre grupos, que también imprime, serviría de criterio.
- Con dimensiones impares, el grupo más pequeño deja en negro su última fila o columna. La autoprueba lo cubre.
- Si el contraste de la palabra fuera menor, habría que aumentar el kernel gaussiano (7×7 o 9×9).
