# Fundamento técnico

> Volver al [README](../README.md) · Correspondencia con clase: [CORRESPONDENCIA_CLASE.md](CORRESPONDENCIA_CLASE.md) · Pruebas: [PRUEBAS.md](PRUEBAS.md)

**Sistema de generación de estelas temporales mediante segmentación y análisis de movimiento en vídeo utilizando OpenCV.**
Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev.

![Original (izquierda) y composición con estelas (derecha), fotograma 100 de la demostración](../resultados/comparacion_esquiva_t100.png)

## 1. Objetivos

**General.** Desarrollar en C++17 con OpenCV un sistema que, a partir de vídeo de una webcam o de un archivo, genere automáticamente estelas temporales de un sujeto en movimiento: varias copias semitransparentes de sus posiciones anteriores que se desvanecen con el tiempo, con el sujeto actual nítido y el fondo intacto.

**Específicos.**

1. Adquirir vídeo con `VideoCapture` desde webcam o archivo, validando la entrada.
2. Obtener un fondo de referencia promediando fotogramas de la escena vacía.
3. Segmentar el cuerpo completo del sujeto: resta con el fondo, umbral, limpieza morfológica, relleno y filtrado por área.
4. Guardar un historial acotado de siluetas con su máscara y su marca temporal.
5. Componer las siluetas con una transparencia que depende de su antigüedad y dejar encima el sujeto actual.
6. Ofrecer controles (trackbars y teclas), vistas de depuración y exportación de vídeo.
7. Verificar el sistema con pruebas automáticas reproducibles que no requieran cámara.

## 2. Descripción del problema

El efecto de referencia (una persona que "esquiva balas" y deja copias translúcidas de sí misma) suele hacerse en un editor de vídeo recortando a la persona fotograma a fotograma. Aquí debe hacerse de forma automática y en tiempo real. El problema central es separar en cada fotograma **qué píxeles son del sujeto y cuáles del fondo**: si se mezclaran fotogramas completos, el resultado sería una imagen borrosa en la que el sujeto actual también se vuelve transparente. Solo las siluetas deben repetirse.

Supuesto de trabajo de esta primera versión: **cámara fija y fondo estático**.

## 3. Fundamentos de formación y procesamiento de imágenes

- **Formación.** La cámara proyecta la escena 3D sobre el sensor (modelo estenopeico, Unidad 1, apartado 1.3). El sensor **muestrea** la imagen en una rejilla de M × N píxeles y **cuantifica** cada valor; con 8 bits por canal hay 2⁸ = 256 niveles (Unidad 1, apartado 1.4).
- **Representación.** Un fotograma es una matriz `cv::Mat` de tipo `CV_8UC3` (M × N × 3, en orden BGR en OpenCV). Una máscara es `CV_8UC1`: 255 = sujeto, 0 = fondo.
- **Almacenamiento.** Según `b = M × N × k` (Unidad 1), cada estela guarda M × N × 3 bytes de silueta y M × N de máscara (4·M·N bytes: 1,23 MB a 640×480) y, dentro de su recuadro, el color ya preparado (3 bytes por píxel) y la opacidad (4 bytes, `float`). En el peor caso (recuadro = imagen completa) son 11·M·N bytes, 3,4 MB a 640×480: unos 20 MB con 6 estelas (valor inicial) y 169 MB con el límite duro de 50.
- **Vídeo con cámara fija.** Un píxel del fondo solo cambia por el ruido del sensor (y por cambios de luz). Por eso la diferencia con un fondo de referencia identifica al sujeto.
- **Ruido.** Se modela como ruido gaussiano aditivo; un suavizado gaussiano 5×5 (Ejemplo 6) reduce su varianza antes de restar.

## 4. Detección de movimiento frente a segmentación del sujeto

| | Detección de cambios (Ejemplo 5) | Segmentación por resta con el fondo (este proyecto) |
|---|---|---|
| Operación | `absdiff(fotograma_t, fotograma_t−1)` | `absdiff(fotograma_t, fondo)` |
| Qué marca | Píxeles que **cambiaron** entre dos fotogramas: los bordes delantero y trasero del movimiento | Píxeles que **no son fondo**: el cuerpo completo |
| Sujeto quieto | Desaparece | Se sigue detectando |
| Interior de color uniforme | No se detecta (no cambia) | Se detecta |

Medición real (prueba T14, rectángulo de 40 px de ancho que avanza 8 px por fotograma): IoU medio con la máscara verdadera = **0,964** para la resta con el fondo (0,995 sin Canny, que añade ~1 px de borde) y **0,167** para la diferencia entre fotogramas consecutivos. El valor 0,167 coincide con el teórico: la diferencia consecutiva solo cubre una franja de 8 px dentro del sujeto (intersección 8 × 80 = 640 px) y otra fuera (unión 48 × 80 = 3840 px), y 640 / 3840 = 0,167.

![Verdad | resta con el fondo | absdiff consecutivo](../resultados/segmentacion_vs_absdiff_t15.png)

## 5. Algoritmo

Por cada fotograma `F` (función `GeneradorEstelas::procesar`):

1. **Validación.** Solo se aceptan imágenes `CV_8UC3` no vacías.
2. **Suavizado.** `GaussianBlur(F, Fs, 5×5)`.
3. **Calibración del fondo** (solo al inicio o al pulsar `f`). Con cámara se esperan 3 s para que la persona salga del encuadre; después se promedian 30 fotogramas: `B = (1/30) Σ Fⱼ` (`accumulate` y `convertTo`). El fondo se suaviza igual que cada fotograma.
4. **Diferencia y umbral.** `D(p) = max_c |Fs_c(p) − B_c(p)|`, el mayor cambio entre los canales B, G y R, de modo que un cambio solo de color también cuenta. `M(p) = 255` si `D(p) > umbral`.
5. **Apertura** (Ejemplo 7) con un elemento elíptico de tamaño `Kernel`: quita puntos sueltos.
6. **Bordes nuevos (Canny).** Se aplica `Canny` al fotograma y al fondo (umbrales `Canny` y 2·`Canny`) y se conservan los bordes que no están en el fondo (con 2 px de tolerancia) y que quedan cerca de lo ya detectado (a menos de un décimo del ancho de la imagen, medido con `distanceTransform`). Se suman a la máscara: marcan el contorno y los rasgos de una cara cuyo color se parece a la pared. Canny reúne el suavizado gaussiano y el gradiente de Sobel del Ejemplo 6, más la supresión de no máximos y la histéresis.
7. **Cierre** con el mismo elemento: une las partes del cuerpo, y los bordes con las regiones.
8. **Cuerpo completo.** `findContours(RETR_EXTERNAL)` + `drawContours(FILLED)` rellenan el contorno exterior de cada región; así se tapan los huecos interiores.
9. **Filtrado por área.** `connectedComponentsWithStats` mide cada región y se descartan las menores al 0,2 % de la imagen (ruido u objetos diminutos, como los proyectiles de la demostración). Las regiones se conservan recorriendo los píxeles con `Mat::at`; sus estadísticas dan también el recuadro del sujeto.
10. **Relleno vertical** (opcional, barrita `Relleno`): en cada columna se rellena desde lo más alto hasta lo más bajo del sujeto.
11. **Preparación de cada estela nueva** (una sola vez y solo dentro de su recuadro): *Borroso* y *Difuminado* (sección 6).
12. **Historial** (sección 7) y **composición** (sección 6).

**Cuando la piel se parece a la pared.** Con la webcam del portátil, la cara del usuario (piel clara frente a una pared crema) quedó como un hueco en la máscara. El color no superaba el umbral, el hueco se abría por un costado (el relleno de contornos no lo tapaba) y las estelas se pintaban sobre la cara. La prueba T16 reproduce el caso con una cara que difiere 25 niveles del fondo (umbral 35):

- Sin ayudas se detecta el 0 % de la cara; con los bordes de Canny, el 100 % (IoU 0,976).
- Con cabello oscuro encima, el relleno vertical solo también la recupera (100 %).
- Sin cabello encima, el relleno no recupera nada (0 %) y Canny sí (100 %).

El relleno viene apagado porque en la demostración, con los brazos abiertos, unió un proyectil pegado al torso con los pies y el IoU de la persona bajó de 0,923 a 0,588.

![Con cabello: sin ayudas | con Canny. Sin cabello: solo relleno | con Canny (prueba T16)](../resultados/cara_camuflada.png)

En paralelo se calcula `absdiff` con el fotograma anterior (como en el Ejemplo 5) solo para mostrarlo en la ventana de depuración.

## 6. Composición alfa

Sea `Fₜ` el fotograma actual y `Mₜ` su máscara. Cada estela `i` aporta un color `Cᵢ`, una opacidad por píxel `Oᵢ(p)` entre 0 y 1 y un alfa por antigüedad `αᵢ`. Las estelas se recorren de la más antigua a la más reciente:

```
S₀ = Fₜ                                                   (base: fondo estable + escena actual)
Sᵢ(p) = wᵢ(p) · Cᵢ(p) + (1 − wᵢ(p)) · Sᵢ₋₁(p),   wᵢ(p) = αᵢ · Oᵢ(p)
Salida(p) = Fₜ(p) si Mₜ(p) = 255,  Sₖ(p) en otro caso      (sujeto actual opaco encima)
```

En código: `blendLinear(color, zona, pesos, 1 − pesos, zona)` dentro del recuadro de cada estela y, al final, `frame.copyTo(salida, mascaraActual)`.

**Borroso y Difuminado.** Al guardar una estela con silueta `Eᵢ` y máscara `Mᵢ` se calculan `Cᵢ` y `Oᵢ`, con r = max(Borroso, Difuminado):

- `Oᵢ = GaussianBlur(Mᵢ / 255)` con radio r. Con r = 0 es la máscara binaria; con r > 0 el contorno baja de 1 a 0 de forma gradual y la estela se funde con el fondo.
- `Cᵢ = GaussianBlur(Eᵢ) / GaussianBlur(Mᵢ / 255)` (desenfoque normalizado). La silueta guardada es negra fuera del cuerpo: un desenfoque simple oscurecería el contorno, mientras que al dividir entre la máscara desenfocada solo se promedian píxeles del sujeto. Dentro de la silueta, `Cᵢ` es la silueta nítida (Borroso = 0) o desenfocada con radio Borroso; fuera, el color se extiende con radio r para que el contorno suave tenga color.

Con Borroso = Difuminado = 0, `Oᵢ` es la máscara binaria y la fórmula es la mezcla alfa clásica dentro de la silueta. Medición (T15): con borde duro hay 0 columnas de transición en el contorno y con Difuminado 10 hay 7; no aparece halo oscuro (el canal R del contorno nunca baja del fondo: mínimo 149,5 para un fondo de 150); con Borroso 8 el ruido dentro de la estela baja de 2,81 a 1,84.

![Borde duro, Difuminado 10 y Borroso 8 (prueba T15, ampliado 3 veces)](../resultados/borde_duro_difuminado_borroso.png)

- Fuera de las estelas y de su contorno la salida es **idéntica** al fotograma actual: el fondo no se duplica ni se difumina (T06: diferencia máxima 0 en 55 829 píxeles).
- Las estelas nuevas se dibujan después de las antiguas y quedan encima.
- El sujeto actual se copia al final, nítido, y no lo tapa ninguna estela (T07: diferencia 0 aunque haya 5151 píxeles de estelas debajo).
- Se usa el fotograma actual como base, y no la imagen del fondo de referencia, para que la escena siga viva (luz, objetos) y para que un hueco en la máscara del sujeto actual no muestre el fondo vacío.

**Transparencia según la antigüedad** (progresión lineal):

```
αᵢ = (Intensidad / 100) · (1 − edadᵢ / (N · s))
edadᵢ = fotograma actual − fotograma en que se guardó la estela
N = máximo de estelas,  s = separación en fotogramas
```

La estela recién guardada vale `Intensidad` y llega a 0 justo cuando se descarta, así que se desvanece sin saltos. Medición real (T05, Intensidad 80, N = 4, s = 6, Borroso y Difuminado en 0): α teórico 0,60 / 0,40 / 0,20 para edades 6 / 12 / 18, y el mismo valor medido en los píxeles de la imagen compuesta.

## 7. Buffer temporal

- Estructura `Estela { silueta, mascara, fotograma, tiempoMs, caja, color, opacidad }`; los tres últimos son el recuadro y el resultado de Borroso y Difuminado. La silueta guarda solo los píxeles del sujeto (`frame.copyTo(silueta, mascara)` deja el resto en negro), así que aunque hubiera un error de composición no podría copiarse el fondo.
- Contenedor `std::deque<Estela>`: se agrega al final (`push_back`) y se descarta por el inicio (`pop_front`).
- Se guarda una silueta cada `s` fotogramas (parámetro **Separacion**), y solo si hay sujeto. Así las siluetas no se amontonan: a 30 fps y s = 6 hay 5 siluetas por segundo.
- Se descarta una estela cuando su edad llega a `N · s` o cuando hay más de `N`. El tamaño nunca supera `N` (T04), y `N` se limita a 50 aunque el trackbar o el código pidan más (T08 prueba 1000).
- Si el sujeto sale de la escena no se guardan siluetas nuevas y las existentes se desvanecen solas por su edad.

## 8. Parámetros

| Trackbar | Rango | Inicial | Efecto |
|---|---|---|---|
| Umbral | 0–255 | 35 | Diferencia mínima con el fondo. Bajo: más ruido; alto: huecos en el cuerpo |
| Kernel | 0–31 (se usa impar ≥ 1) | 7 | Tamaño de la apertura/cierre |
| Canny | 0–100 | 30 | Umbral bajo de Canny para los bordes nuevos (el alto es el doble); 0 = apagado |
| Relleno | 0–1 | 0 | Relleno vertical por columnas |
| Estelas | 0–20 | 6 | N, máximo de siluetas anteriores (0 = sin estelas) |
| Separacion | 0–30 (se usa ≥ 1) | 6 | s, fotogramas entre siluetas |
| Intensidad | 0–100 | 70 | Opacidad (%) de la estela más reciente |
| Borroso | 0–30 | 5 | Radio del desenfoque de cada estela |
| Difuminado | 0–30 | 10 | Radio del contorno suave de cada estela |
| Efecto | 0–1 | 1 | Activa o desactiva la composición |

Umbral, Kernel, Canny y Relleno están en la ventana `Depuracion`, junto a la máscara; el resto, en `Composicion`.

## 9. Limitaciones

Estas limitaciones se derivan del diseño. La webcam integrada del portátil se probó (apertura, velocidad, calibración y una sesión de unos 10 minutos), pero la calidad del efecto con una persona real no se midió con números (ver [PRUEBAS.md](PRUEBAS.md)).

- **Cámara móvil.** Si la cámara se mueve, toda la imagen difiere del fondo y la máscara cubre todo. Hace falta trípode o apoyo fijo.
- **Iluminación y exposición automática.** Las webcams reajustan exposición y balance de blancos cuando alguien entra en la escena; el cambio global aparece como "sujeto". Con la webcam del portátil, el brillo medio pasó de 58 a 112 en los primeros 3 s mientras la exposición se ajustaba; por eso se espera antes de calibrar. Se mitiga recalibrando (`f`), subiendo el umbral o fijando la exposición de la cámara.
- **Calibrar con la persona dentro.** Si el fondo se captura con la persona en la imagen, al moverse queda una mancha fija donde estaba. Hay que salir del encuadre y pulsar `f`.
- **Sombras.** La sombra de la persona difiere del fondo, se segmenta como sujeto y deja estelas de sombra.
- **Oclusiones y cambios en la escena.** Un objeto que se mueve (una silla) pasa a ser "sujeto" hasta recalibrar.
- **Ropa o piel parecida al fondo.** Produce huecos. El relleno de contornos tapa los interiores; Canny recupera los que tienen bordes (contorno, ojos, boca) y el relleno vertical los que quedan entre el cabello y el cuerpo. Una zona sin bordes y sin nada encima y debajo puede seguir faltando.
- **Canny agranda un poco la máscara** (~1 px de borde): el IoU del rectángulo de prueba baja de 0,995 a 0,958. Rellenar de más casi no se nota en la composición (es fondo sobre fondo).
- **Relleno vertical.** Supone una persona erguida: con los brazos abiertos o un objeto pegado al costado rellena hasta los pies (en la demostración el IoU de la persona bajó de 0,923 a 0,588). Por eso viene apagado.
- **El relleno también tapa huecos reales** (un brazo en jarra): se copia un poco de fondo dentro de la estela. Como el fondo es estático, se mezcla fondo con fondo y apenas se nota.
- **Movimiento rápido.** Con una cámara real el desenfoque de movimiento deja bordes semitransparentes; las estelas muestran posiciones discretas, no un trazo continuo.
- **Objetos pequeños.** Una región menor al 0,2 % de la imagen se descarta, también si es una persona muy lejana.
- **Calibración.** La escena debe estar vacía en los primeros fotogramas (archivo) o 3 s después de arrancar (cámara).
- **Borroso y Difuminado se aplican al guardar cada estela.** Al mover esas barritas cambian las estelas nuevas; las existentes conservan el valor con que se guardaron hasta desaparecer (N·s fotogramas, poco más de un segundo con los valores iniciales).
- **Ventanas en Wayland.** Con la plataforma Wayland nativa de Qt, OpenCV 5 mostraba la imagen en 1×1 (medido con `getWindowImageRect`); el programa usa XWayland. Un equipo Wayland sin XWayland vuelve a la plataforma nativa y puede mostrar mal las ventanas.
- **OpenCV 4.** El código evita funciones que cambiaron de módulo en OpenCV 5 (como `contourArea`), pero solo se compiló y probó con OpenCV 5.0.0.

## 10. Posibles mejoras

1. Eliminar sombras con HSV (Ejemplo 3): una sombra baja el brillo V pero conserva aproximadamente el tono H y la saturación S del fondo.
2. `BackgroundSubtractorMOG2` como modo alternativo, con tasa de aprendizaje 0 después de entrenar para no absorber a una persona quieta.
3. Guardar también la silueta y la máscara solo dentro del recuadro (hoy solo el color y la opacidad lo están) para ahorrar memoria.
4. Desvanecimiento exponencial o un tinte de color distinto por estela.
5. `cv::UMat` (OpenCL), según el tutorial del docente, para resoluciones altas.
6. Un modelo neuronal de segmentación de personas, solo si se necesita trabajar con cámara en movimiento.
