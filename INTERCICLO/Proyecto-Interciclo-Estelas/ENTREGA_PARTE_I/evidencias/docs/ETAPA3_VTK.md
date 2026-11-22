# Etapa 3: integración espacial 3D con VTK (`cv::viz`)

> Volver al [README](../../codigo/README.md) · Etapa 2: [ETAPA2_OPENCL.md](ETAPA2_OPENCL.md) · Pruebas: [PRUEBAS.md](PRUEBAS.md) · Fundamento: [FUNDAMENTO_TECNICO.md](FUNDAMENTO_TECNICO.md) · Correspondencia: [CORRESPONDENCIA_CLASE.md](CORRESPONDENCIA_CLASE.md)

Proyecto integrador, Parte I · Visión por Computador · Universidad Politécnica Salesiana, Cuenca · Docente: Vladimir Robles Bykbaev. Rama `feat/integrador-etapa3-vtk`, 21 de noviembre de 2026.

Todas las cifras salen de ejecuciones reales en el equipo de la Etapa 2 (i7-11370H, RTX 3060 Laptop, Intel Iris Xe, OpenCV 4.14 con VTK 9.7.1, pantalla de 1920×1080 a 144 Hz). Los archivos originales están en [`resultados/etapa3/`](../resultados/etapa3).

## 1. Resumen de la implementación

- **La salida del efecto ya no se muestra en una ventana 2D.** Es la textura dinámica de un objeto 3D en una ventana VTK (`cv::viz::Viz3d`), en uno de dos objetos:
  - un **plano** (`viz::WImage3D`), el pedido principal;
  - un **prisma** de seis caras (`viz::WMesh` con coordenadas de textura), que gira alrededor de su eje vertical a la velocidad que se elija.
- **La textura cambia en cada fotograma, con una sola copia** de la imagen procesada por fotograma, también para las seis caras del prisma.
- **Interacción:** con el ratón se gira la cámara, se acerca (rueda) y se desplaza (botón central). Las barritas siguen en la ventana `Controles` (HighGUI), con tres nuevas: `Objeto 3D`, `Giro` y `Depuracion`.
- **Los dos pipelines de la Etapa 2 siguen funcionando.** Con OpenCL, la textura es la salida real de la GPU, bajada una sola vez de la VRAM.
- **Geometría pura y probada sin ventana:** el mapeo de píxeles a textura, las poses de las caras y la proyección. La prueba T37 compara esa matemática con lo que dibuja VTK y la diferencia es de **1,8 a 2,5 px**.
- **Lo que no cambió:** el núcleo `EcoBocetoT<M>` y los modos anteriores. `--2d` conserva la ventana clásica, el modo siluetas sigue en 2D, y `--sin-ventanas --salida-3d` dibuja la vista fuera de pantalla (EGL, en la RTX) y la exporta a vídeo.
- **Pruebas: 39 de 39** con OpenCV 4.14 y con OpenCV 5.0. Con ASan + UBSan no hay ningún error de memoria.
- **Hallazgo principal de rendimiento:** en este portátil (Optimus), la ventana VTK dibuja por defecto en la **Intel integrada**. Mientras tanto la NVIDIA queda ociosa y baja de energía, y el pipeline OpenCL se vuelve ~6 veces más lento. Con PRIME, la NVIDIA procesa y dibuja: **72 FPS reales con vsync y 118 sin él**, contra 25 FPS por defecto (sección 7).

## 2. Archivos modificados

| Archivo | Cambio |
|---|---|
| `Vista3D.hpp/.cpp` (nuevos) | Geometría sin `viz`: `tamPlano`, `carasPrisma`, `coordTextura`, `puntoLocal`, `mallaPrisma`, `poseObjeto`, `poseCamara`, `camaraInicial`, `proyectar`. Clase `Vista3D`: `mostrar`, `texto`, `presentar`, `captura`, `cerrada`, `tecla`, `intrinsecos`, `camara`, `fijarCamara` |
| `Principal.cpp` | Vista 3D como salida principal del modo eco; opciones `--2d`, `--objeto`, `--giro`, `--salida-3d` y `--sin-pausa`; barritas `Objeto 3D`, `Giro` y `Depuracion`; teclas de la ventana VTK; tiempos de escena, presentación y bucle; resumen al salir |
| `Rendimiento.cpp/.hpp` | La memoria del proceso en la GPU se lee con `nvidia-smi pmon`, que incluye los contextos gráficos (OpenGL de VTK) además de los de cómputo |
| `tests/Pruebas.cpp`, `CMakeLists.txt` | Pruebas T32–T39; `viz` como componente opcional (`OPTIONAL_COMPONENTS viz`) |
| `docs/graficas_etapa3.py` (nuevo) | Gráfica de latencia con y sin VTK a partir de las mediciones |
| `EcoBoceto.*` | Sin cambios |

## 3. Arquitectura de renderizado

```mermaid
flowchart LR
    A["Cámara o vídeo<br/>VideoCapture → Mat BGR (RAM)"] --> B{"Pipeline<br/>(barrita OpenCL)"}
    B -- CPU --> C["EcoBoceto (Mat)<br/>boceto + eco"]
    B -- OpenCL --> D["copyTo: RAM → VRAM NVIDIA<br/>EcoBocetoOCL (UMat)<br/>copyTo: VRAM → RAM"]
    C --> E["salida: Mat BGR en RAM"]
    D --> E
    E --> F["Vista3D::mostrar<br/>plano: WImage3D::setImage<br/>prisma: WMesh nueva con la misma geometría<br/>(una copia BGR → RGB)"]
    F --> G["VTK sube la textura a la GPU que dibuja<br/>Intel (por defecto) o NVIDIA (PRIME)"]
    G --> H["Rasterizado: local → objeto → mundo → cámara → K<br/>(s, t) interpolados con perspectiva"]
    H --> I["Ventana VTK 1280×720<br/>ratón: girar, acercar, desplazar"]
    E -.->|"--salida"| J["VideoWriter 2D"]
    H -.->|"--salida-3d"| K["getScreenshot → VideoWriter 3D"]
```

En cada vuelta del bucle principal:

1. Se lee un fotograma y se procesa en la CPU o en OpenCL. Si es OpenCL: subida, núcleo y bajada, con `ocl::finish()`.
2. `Vista3D::mostrar` copia la salida a la textura (**escena**) y coloca el objeto con su giro θ = ω·t, donde t es el tiempo real; el giro no depende de los FPS.
3. `Viz3d::spinOnce(1, true)` dibuja y atiende el ratón y el teclado (**presentación**). Fuera de pantalla, `getScreenshot()` dibuja y lee la imagen.
4. `waitKey` atiende las ventanas HighGUI. En la ventana VTK la app solo usa espacio, `b`, `g` y ESC: las demás teclas son de VTK (`r` recentra la cámara, `j` guarda una captura, `q` cierra).

**Transferencias.** Con OpenCL hay una sola bajada VRAM → RAM por fotograma, la medida en la Etapa 2 (0,30 ms en el estado rápido). Después hay una copia RAM → RAM a la imagen VTK (0,55–0,8 ms) y una subida a la GPU que dibuja, dentro de la presentación. La ventana `Depuracion` bajaba 5 imágenes intermedias más; ahora es opcional y está apagada por defecto. Con PRIME, la imagen vuelve a la misma NVIDIA de donde salió. Evitarlo exigiría compartir memoria entre OpenCL y OpenGL (`cl_khr_gl_sharing`), algo que `cv::viz` no permite porque VTK crea su propio contexto (sección 9).

**Por qué una sola textura para el prisma.**
- `viz` no permite cambiar la textura de una malla, así que en cada fotograma se crea una `WMesh` nueva con la misma geometría y la imagen nueva: una copia y una textura para las 6 caras.
- Hacer `setImage` en seis `WImage3D` costaba 5,05 ms de copia y 11,6 ms de render a 1280×720, contra 1,07 y 4,4 ms con la malla (medido fuera de pantalla).
- Se descartó compartir la textura con la API de VTK: su paquete de CMake falla con CMake 4 por dependencias opcionales (MPI).

## 4. Explicación matemática

### 4.1 Sistemas de coordenadas

Todo usa la convención de OpenCV, que es la del modelo pinhole de la Unidad 1: x a la derecha, **y hacia abajo**, z hacia adelante.

| Sistema | Coordenadas | Relación |
|---|---|---|
| Imagen | píxel (u, v): u columna, v fila (hacia abajo); tamaño W × H | la salida del efecto |
| Textura | (s, t) ∈ [0, 1]² | s = (u + ½) / W,  t = (v + ½) / H (centro del píxel) |
| Local de la cara | (X_l, Y_l, 0); la cara está en su plano XY y su eje z_l apunta hacia adentro del objeto | X_l = (s − ½)·a,  Y_l = (t − ½)·b, con a × b el tamaño de la cara |
| Objeto | P_o | P_o = R_i P_l + c_i (pose de la cara i) |
| Mundo | P_w | P_w = R_y(θ) P_o (giro del objeto) |
| Cámara | P_c = (X_c, Y_c, Z_c) | P_c = R_cᵀ (P_w − C) |
| Pantalla | (u', v') | u' = f X_c / Z_c + c_x,  v' = f Y_c / Z_c + c_y |

`viz` dibuja una imagen derecha cuando se mira su plano desde −z_l. Por eso el eje z_l de cada cara apunta hacia adentro y cada cara se ve derecha desde afuera.

### 4.2 Transformaciones afines: rotación y traslación

Cada pose es una transformación afín rígida en coordenadas homogéneas (`cv::Affine3d`):

```
T = | R  t |      P' = R P + t,   con Rᵀ R = I y det R = +1 (rotación propia, sin reflexión)
    | 0  1 |
```

**Caras del prisma.** El prisma mide w × h × p, con h = p = 3 y w = 3·W/H (4 con 4:3). Las columnas de R_i son los ejes locales expresados en el objeto (`makeTransformToGlobal`).

| Cara | x_l | y_l | z_l (hacia adentro) | centro c_i | tamaño |
|---|---|---|---|---|---|
| frente | (1, 0, 0) | (0, 1, 0) | (0, 0, 1) | (0, 0, −p/2) | w × h |
| atrás | (−1, 0, 0) | (0, 1, 0) | (0, 0, −1) | (0, 0, p/2) | w × h |
| derecha | (0, 0, 1) | (0, 1, 0) | (−1, 0, 0) | (w/2, 0, 0) | p × h |
| izquierda | (0, 0, −1) | (0, 1, 0) | (1, 0, 0) | (−w/2, 0, 0) | p × h |
| arriba | (1, 0, 0) | (0, 0, −1) | (0, 1, 0) | (0, −h/2, 0) | w × p |
| abajo | (1, 0, 0) | (0, 0, 1) | (0, −1, 0) | (0, h/2, 0) | w × p |

- Las seis cumplen x_l × y_l = z_l, es decir, det = +1, y z_l · c_i < 0 (el eje apunta hacia adentro). T37 lo verifica con un error menor que 10⁻¹².
- Con p = h, cuatro caras conservan la proporción de la imagen; las laterales son cuadradas y la comprimen.
- La malla tiene 24 vértices (4 por cara, sin compartir, para que cada uno lleve sus (s, t)) y 12 triángulos. Juntos forman exactamente 8 esquinas distintas (T37).

**Giro del objeto** alrededor del eje vertical, θ = ω·t (ω en °/s, barrita `Giro`):

```
R_y(θ) = |  cos θ   0   sin θ |
         |    0     1     0   |
         | −sin θ   0   cos θ |
```

T37 comprueba que R_y(90°) lleva x a −z y conserva y.

**Cámara.** `viz::makeCameraPose(C, F, y_dir)` construye la pose cámara → mundo [R_c | C] así:
- z = (F − C) / ‖F − C‖;
- x = (y_dir × z) / ‖y_dir × z‖;
- y = z × x;
- R_c = [x y z].

`poseCamara` repite esa fórmula y T37 confirma que da lo mismo que `viz` (diferencia 0 en 4.14; 1,1·10⁻¹⁶ en 5.0). Con y_dir = (0, 1, 0), el eje y de la cámara apunta hacia +y del mundo (abajo) y la imagen se ve derecha. La primera versión usó (0, −1, 0), "arriba", y la imagen salió girada 180°.

La transformación completa de un punto de la cara al píxel de la pantalla es:

```
s · [u', v', 1]ᵀ = K · [R_cᵀ | −R_cᵀ C] · R_y(θ) · [R_i | c_i] · [X_l, Y_l, 0, 1]ᵀ
```

### 4.3 Proyección pinhole de una superficie 3D sobre el plano de imagen

La cámara de VTK es una cámara pinhole sin distorsión, con un ángulo de visión vertical θ_v = 30° y píxeles cuadrados:

```
f = (H_v / 2) / tan(θ_v / 2),   c = (W_v / 2, H_v / 2),   K = | f  0  c_x |
                                                             | 0  f  c_y |
                                                             | 0  0   1  |
```

- Para la ventana de 1280×720, f = 360 / tan 15° = 1343,5 px.
- Para la de 640×480 de las pruebas, f = 895,7 px. `Vista3D::intrinsecos()` la lee de `viz::Camera`.
- Es el mismo modelo de la Unidad 1: s·[u', v', 1]ᵀ = K [R | t] [X, Y, Z, 1]ᵀ. El centro óptico es la posición de la cámara, y la imagen se forma en el plano a distancia f.

**Cada cara se proyecta con una homografía.** En una cara Z_l = 0, así que el producto anterior se reduce a una matriz 3×3. Llamemos r₁ y r₂ a las dos primeras columnas, y t' a la traslación, de la rotación total cara → cámara. Entonces:

```
[u', v', 1]ᵀ ∝ K · [r₁  r₂  t'] · A · [u, v, 1]ᵀ = H · [u, v, 1]ᵀ

con A = | a/W   0    a/(2W) − a/2 |    (píxel de la imagen → punto local de la cara)
        |  0   b/H   b/(2H) − b/2 |
        |  0    0          1      |
```

H = K [r₁ r₂ t'] A es la proyección de la superficie 3D sobre el plano de imagen: una homografía, como la de un plano visto por una cámara en la Unidad 1. Al rasterizar, la GPU interpola (s/Z_c, t/Z_c, 1/Z_c) linealmente en la pantalla. Esa es la interpolación "con perspectiva" que mantiene rectas las líneas de la textura.

**Verificación con el render real (T37).** Se proyectaron las cuatro esquinas del plano blanco con K y la pose de la cámara que reporta VTK, y se buscaron en la captura (círculos amarillos: proyectadas; cruces celestes: detectadas):

| Vista | Error máximo |
|---|---|
| frontal | 1,81 px |
| objeto girado 35° | 2,45 px |
| cámara oblicua | 1,94 px |

El detector toma el centro del último píxel blanco, medio píxel hacia adentro del borde.

| Frontal | Objeto girado 35° | Cámara oblicua |
|---|---|---|
| ![](../../figuras/etapa3_T37_pinhole_0.png) | ![](../../figuras/etapa3_T37_pinhole_35.png) | ![](../../figuras/etapa3_T37_pinhole_0_oblicua.png) |

### 4.4 Mapeo de píxeles a coordenadas de textura

- `viz` copia la fila v de la imagen a la fila v de la textura, invirtiendo BGR a RGB.
- Los vértices de cada cara llevan (s, t) = (0, 0), (1, 0), (1, 1) y (0, 1), en el orden arriba-izquierda, arriba-derecha, abajo-derecha y abajo-izquierda.
- Dentro de cada triángulo, (s, t) se interpolan como en 4.3. El muestreo por defecto de `viz` es el vecino más cercano: cada píxel de la pantalla toma el texel (⌊s·W⌋, ⌊t·H⌋).
- La iluminación está apagada, como en `WImage3D`; en `WMesh` se apaga con `LIGHTING = 0`. Así el color en pantalla es el del texel, sin sombrear.
- **T33** proyecta el centro de cuatro cuadrantes de colores y encuentra exactamente (0, 0, 255), (0, 255, 0), (255, 0, 0) y (255, 255, 255) en la captura.
- **T34** codifica el número de fotograma en el color y lee los 120 fotogramas en orden, también al cambiar de plano a prisma.

### 4.5 Planos de recorte y "volumen de giro"

VTK solo dibuja lo que está entre dos planos perpendiculares a la vista, a distancias n < f (near y far). Los calcula con los límites de los objetos visibles, ampliados un poco.

- **Para el plano, de grosor cero, el rango queda en ±1 % de la distancia.** Al girarlo un ángulo θ, sus bordes se alejan ±(w/2)·sin θ en profundidad y se cortan: con 35°, T37 medía 87 px de error hasta que se corrigió.
- **La corrección** es un cubo invisible (opacidad 0) que encierra lo que barre el objeto al girar alrededor de y. Su radio es r = w/2 para el plano y r = √((w/2)² + (p/2)²) para el prisma. VTK lo incluye al calcular el recorte y al encuadrar la cámara.
- **Consecuencia:** el encuadre inicial (`resetCamera`, que pone el foco en el centro del objeto para que el ratón gire a su alrededor) ajusta esa esfera. El plano ocupa ~45 % de la altura, y la rueda del ratón acerca.

## 5. Evidencia visual (capturas reales)

**En la pantalla real** (ventana VTK en el escritorio, `getScreenshot` de la ventana visible), con los primeros 150 fotogramas de `vtest.avi`:

| Prisma girando, OpenCL, dibuja la Intel | Plano, OpenCL, dibuja la NVIDIA (PRIME) |
|---|---|
| ![](../../figuras/etapa3_captura_pantalla_prisma_intel.png) | ![](../../figuras/etapa3_captura_pantalla_plano_nvidia_prime.png) |

El texto de cada captura lo escribió la propia aplicación:
- **Intel:** "GPU 23 % P8 210 MHz PCIe gen1". La NVIDIA estaba en reposo y el pipeline OpenCL tardaba 13 ms.
- **PRIME:** "GPU 27 % P0 1425 MHz PCIe gen4" y 298 MB de memoria del proceso en la GPU (cómputo + gráficos). El pipeline tardaba 2,5 ms.

**Vídeos:**
- [`vista3d_prisma_pantalla.mp4`](../../video/evidencias/vista3d_prisma_pantalla.mp4): capturado de la ventana en pantalla.
- [`vista3d_prisma_demo_fuera_de_pantalla.mp4`](../../video/evidencias/vista3d_prisma_demo_fuera_de_pantalla.mp4): la demo sintética dibujada fuera de pantalla (T39).

**De las pruebas:**
- [`T33_plano_cuadrantes.png`](../../figuras/etapa3_T33_plano_cuadrantes.png): orientación de la textura.
- [`T35_vista3d_cpu_opencl_t100.png`](../../figuras/etapa3_T35_vista3d_cpu_opencl_t100.png): la misma vista con la salida de la CPU y con la de OpenCL.
- [`T39_prisma_t120.png`](../../figuras/etapa3_T39_prisma_t120.png): el prisma exportado.

## 6. FPS y consumo de recursos

Pantalla real, con los primeros 150 fotogramas de `vtest.avi` (768×576) y `--sin-pausa`. Se dan las medianas sin los 30 primeros fotogramas ([`app_pantalla.txt`](../resultados/etapa3/app_pantalla.txt)).

- **Proceso** incluye las transferencias de OpenCL.
- **Escena** es la copia a la textura (`mostrar`).
- **Presentación** es `spinOnce(1, true)`: render, intercambio de búferes (con espera al refresco si hay vsync) y 1 ms de eventos.
- **FPS reales** = 1000 / mediana del bucle completo.

| Configuración | Pipeline | Proceso (ms) | Escena (ms) | Presentación (ms) | Bucle (ms) → FPS reales | RAM pico | Memoria en la NVIDIA |
|---|---|---|---|---|---|---|---|
| Sin ventanas (solo proceso) | CPU | 32,99 | – | – | 34,94 → **28,6** | 126,8 MB | 0 MB |
| Sin ventanas (solo proceso) | OpenCL | 0,32 + 1,53 + 0,29 = 2,14 | – | – | 3,83 → **261,4** | 288,7 MB | 146 MB |
| Ventana 2D | CPU | 33,11 | – | – | 44,42 → 22,5 | 184,8 MB | 0 MB |
| Ventana 2D | OpenCL | 0,35 + 1,81 + 0,30 = 2,54 | – | – | 15,32 → 65,3 | 355,8 MB | 146 MB |
| VTK plano, Intel (por defecto) | CPU | 33,11 | 0,57 | 17,80 | 55,71 → 18,0 | 224,5 MB | 0 MB |
| VTK plano, Intel (por defecto) | OpenCL | 2,38 + 9,10 + 1,66 = **13,26** | 0,58 | 18,30 | 39,23 → 25,5 | 393,3 MB | 146 MB |
| VTK prisma girando, Intel | CPU | 33,86 | 0,79 | 17,91 | 56,50 → 17,7 | 228,2 MB | 0 MB |
| VTK prisma girando, Intel | OpenCL | 2,27 + 8,62 + 1,65 = 12,67 | 0,77 | 18,31 | 35,40 → 28,2 | 395,5 MB | 146 MB |
| VTK plano, Intel sin vsync | OpenCL | 1,87 + 9,28 + 0,87 = 12,78 | 0,56 | 11,51 | 29,92 → 33,4 | 393,3 MB | 146 MB |
| VTK plano, NVIDIA (PRIME) | OpenCL | 0,34 + 1,87 + 0,30 = **2,54** | 0,57 | 7,75 | 13,90 → **71,9** | 515,3 MB | 298 MB |
| VTK plano, NVIDIA (PRIME) sin vsync | OpenCL | 0,35 + 1,75 + 0,30 = 2,42 | 0,56 | 2,50 | 8,46 → **118,2** | 471,3 MB | 298 MB |
| VTK plano, Intel, con la pausa de 23 ms | OpenCL | 2,02 + 8,90 + 1,65 = 12,58 | 0,55 | 17,16 | 55,47 → 18,0 | 393,2 MB | 146 MB |

- **Escena 3D** cuesta 0,55–0,8 ms por fotograma (768×576), con plano o con prisma.
- **Memoria de la NVIDIA:** con PRIME, el contexto OpenGL de VTK suma ~152 MB (298 contra 146). Con la Intel, la memoria de la gráfica integrada sale de la RAM del sistema y `nvidia-smi` no la ve.
- **Fuera de pantalla,** con EGL en la RTX y exportando cada fotograma a 1280×720:
  - el render y la lectura tardan 3,0–3,6 ms con OpenCL;
  - con la CPU sube a 11 ms, porque la GPU solo dibuja y baja de energía;
  - el bucle completo con OpenCL da 80 FPS, incluida la codificación MJPG del vídeo 3D.
- **Las mediciones con ventanas abren la aplicación de verdad;** no hay sustituto sintético para ellas.

## 7. Comparación con y sin VTK

![Latencia del bucle con y sin VTK](../../figuras/etapa3_grafica_latencia_con_y_sin_vtk.png)

1. **Costo de la vista 3D** (escena + presentación) por fotograma:
   - Intel con vsync: ~18,4–19 ms;
   - Intel sin vsync: ~12 ms;
   - NVIDIA con PRIME: ~8,3 ms con vsync (la pantalla va a 144 Hz, 6,9 ms por refresco) y ~3,1 ms sin vsync.
   - La parte propia de la aplicación, la copia a la textura, es menos de 1 ms. El resto es el render y su sincronización con la pantalla.
2. **Con la CPU, el cuello de botella sigue siendo el proceso** (33 ms). VTK baja los FPS de 28,6 (sin ventanas) a 18 (plano o prisma), y la ventana 2D a 22,5.
3. **Con OpenCL, dónde dibuja VTK importa más que VTK mismo:**
   - Si dibuja la Intel, el bucle espera a la integrada, la NVIDIA trabaja a ráfagas y el driver la deja en P8/P5 con PCIe gen1/gen2. El pipeline OpenCL pasa de 2,1 a 13 ms: es el mismo efecto medido "a ritmo de cámara" en la Etapa 2.
   - Con PRIME, la NVIDIA procesa y dibuja, se mantiene en P0 y el pipeline vuelve a 2,5 ms. Son 72 FPS reales con vsync y 118 sin él.
   - **PRIME es la configuración recomendada para la demostración.** Son solo dos variables de entorno para ese proceso, sin cambiar la configuración del sistema.
4. **FPS de proceso y FPS reales son cosas distintas:**
   - los **FPS de proceso** (1000 / ms del pipeline; 467 con OpenCL sin ventanas) dicen cuánto podría procesar la GPU;
   - los **FPS reales** (1000 / ms del bucle completo) dicen cuántos fotogramas ve el usuario.

   La aplicación los muestra con esos nombres y las tablas los separan.

## 8. Resultados de las pruebas

Las 31 pruebas anteriores siguen pasando con las mismas cifras funcionales; solo cambian las mediciones de tiempo y memoria. Las 8 nuevas dibujan de verdad con VTK, fuera de pantalla (EGL en la RTX), sin abrir ventanas. Si una sesión no puede dibujar, quedan omitidas y dicen por qué.

| ID | Caso | Resultado observado | |
|---|---|---|---|
| T32 | Módulo `viz` y render real | VTK 9.7.1; captura de 640×480; centro (255, 255, 255) = textura; fondo (25, 25, 25) | **PASA** |
| T33 | Textura completa y derecha | Los 4 cuadrantes, proyectados con pinhole, caen sobre su color exacto | **PASA** |
| T34 | Actualización dinámica en orden | 120 fotogramas codificados por color, 0 fuera de orden, con cambios de plano a prisma | **PASA** |
| T35 | Integración CPU / OpenCL | La app exporta la vista 3D con los dos pipelines: 170 + 170 fotogramas, diferencia media 0,00 | **PASA** |
| T36 | Uso prolongado | 600 fotogramas del prisma girando (malla nueva en cada uno): RAM 482,2 → 482,2 MB; memoria en la GPU 163 → 163 MB | **PASA** |
| T37 | Poses y proyección | Bases ortonormales (det +1, z hacia adentro), 8 vértices, `poseCamara` = `makeCameraPose`; esquinas proyectadas a 1,81 / 2,45 / 1,94 px del render | **PASA** |
| T38 | Cierre seguro | 10 ventanas creadas, usadas y destruidas: 0 capturas vacías; RAM 481,3 → 481,3 MB; memoria en la GPU 118 → 118 MB | **PASA** |
| T39 | Vídeo de archivo, sin webcam | 170 fotogramas de 1280×720 exportados fuera de pantalla, con el prisma visible en todos y cambio entre fotogramas | **PASA** |

- **Resumen: 39 pasan, 0 fallan, 0 omitidas** con OpenCV 4.14, que compila desde cero sin avisos. Con OpenCV 5.0 también pasan las 39.
- **ASan + UBSan:**
  - T01–T31 pasan con las supresiones del driver de la Etapa 2;
  - T32–T39 pasan sin ningún error de memoria ni de comportamiento indefinido.

  Esas ocho pruebas sí dejan reservas sin liberar, todas en bibliotecas del sistema, ninguna en nuestro código, OpenCV ni VTK:
  - `libdbus-1` y `libnvidia-glsi` (suprimidas);
  - 366 bytes de un módulo del driver ya descargado al salir, iguales con 1 fotograma, con 600 y con 10 ventanas. Para ellas se apagó solo la detección de fugas.
- **En pantalla real** (sección 6), la aplicación con ventanas terminó con código 0 en 13 corridas: CPU, OpenCL, plano, prisma, 2D, Intel, PRIME, con y sin vsync, y exportando la ventana.

## 9. Limitaciones y problemas encontrados

**Problemas resueltos:**
1. **Paquete CMake de VTK.** `find_package(VTK)` falla con CMake 4 porque importa todos los módulos de VTK y faltan dependencias opcionales (MPI). Se abandonó el acceso directo a VTK y se usa solo la API de `viz`.
2. **Imagen girada 180°.** `makeCameraPose` recibe el eje y de la cámara (hacia abajo en OpenCV), no el "arriba". Corregido y verificado (T33).
3. **Prisma recortado y descentrado.** La cámara se colocaba antes de añadir la malla, así que los planos de recorte se calcularon sin ella. Ahora se coloca después, y `resetCamera` pone el foco en el objeto (sección 4.5).
4. **Plano recortado al girar.** Se corrigió con el volumen de giro invisible (sección 4.5), detectado por T37.
5. **`WMesh` dibuja cada polígono como una tira de triángulos.** Un cuadrilátero dado en orden de contorno se doblaba, así que la malla usa 12 triángulos explícitos.
6. **OpenCV 5.0 movió `contourArea` y `approxPolyDP`** al módulo `geometry`. La prueba usa solo funciones presentes en las dos versiones.
7. **`nvidia-smi` no veía la memoria del contexto gráfico.** La consulta de procesos de cómputo no lo incluye; ahora se usa `pmon`.

**Limitaciones:**
- **El giro con el ratón no lo pude validar yo.** Requiere manos en tu escritorio. La matemática de la cámara está probada (T37), pero la interacción (girar, acercar, desplazar, `r`) queda para la prueba en vivo.
- **La webcam no estaba conectada:** todo se probó con vídeos de archivo.
- **Optimus.** Sin PRIME, VTK dibuja en la Intel y el rendimiento de OpenCL cae por la gestión de energía de la NVIDIA. No se puede fijar la frecuencia de la GPU sin permisos de administrador, y no se cambió la configuración del sistema.
- **Viaje de ida y vuelta de la imagen.** Con PRIME, la salida va VRAM → RAM → VRAM. `cv::viz` no comparte memoria entre OpenCL y OpenGL. Las tres partes están medidas: bajada 0,30 ms, copia 0,57 ms y subida dentro de los 2,5 ms de presentación.
- **Costo de la textura en el prisma.** `viz` no permite cambiar la textura de una `WMesh`, así que se crea una nueva en cada fotograma (+0,2 ms frente al plano). T36 muestra que la memoria no crece.
- **La cara trasera del plano se ve en espejo** al girar más de 90°, porque `viz` dibuja las dos caras. El prisma no tiene ese problema.
- **Las caras laterales del prisma son cuadradas** y comprimen la imagen; las otras cuatro conservan su proporción.
- **La memoria de la Intel no es medible** con las herramientas instaladas: sale de la RAM compartida.

## 10. Demostración para el profesor (CachyOS)

Desde la carpeta del proyecto, con el cargador conectado:

```bash
cmake -S . -B build && cmake --build build -j && (cd build && ctest -j4)    # 39 pruebas

# Configuración recomendada: la NVIDIA procesa (OpenCL) y dibuja (PRIME). Webcam 0:
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin --opencl

# Con el vídeo de muestra y el prisma girando:
VIDEO=~/vision-computador/librerias/src/opencv/samples/data/vtest.avi
__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin "$VIDEO" --opencl --objeto prisma --giro 30

# Para comparar: la misma vista dibujando en la Intel (por defecto) y la ventana 2D clásica
./build/vision.bin "$VIDEO" --opencl
./build/vision.bin "$VIDEO" --2d --opencl

# Vídeo de la vista 3D sin abrir ventanas (para el informe o el vídeo en inglés):
./build/vision.bin "$VIDEO" --sin-ventanas --opencl --objeto prisma --giro 30 --salida-3d prisma_3d.avi

# En otra terminal, el consumo de la GPU durante la demostración:
nvidia-smi --query-gpu=pstate,utilization.gpu,clocks.sm,memory.used,pcie.link.gen.gpucurrent --format=csv -l 1
```

Guion sugerido:

1. **Plano texturizado.** Girar la vista con el botón izquierdo, acercar con la rueda, desplazar con el central y volver a encuadrar con `r` (de VTK).
2. **Prisma.** Poner `Objeto 3D` = 1 y `Giro` = 30, y explicar las poses de las caras (sección 4.2).
3. **OpenCL.** Poner `OpenCL` = 1 y comparar los ms de proceso; la tecla `b` hace la comparación controlada.
4. **Pausa.** La barra espaciadora pausa el vídeo y el objeto se puede seguir girando con el ratón.
5. **Depuración.** Poner `Depuracion` = 1 para mostrar las etapas del boceto (cuesta 5 descargas más por fotograma con OpenCL).
6. **Intel frente a NVIDIA.** Mostrar la diferencia entre dibujar en la Intel y en la NVIDIA (sección 7).
