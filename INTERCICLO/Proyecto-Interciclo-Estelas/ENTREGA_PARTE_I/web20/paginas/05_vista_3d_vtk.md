# Visualización 3D con VTK

### 8.3 Integración espacial 3D con VTK (`cv::viz`)

- **Objetos:**
  - un **plano** `viz::WImage3D`, cuya textura se actualiza con `setImage` en cada fotograma;
  - un **prisma** de seis caras `viz::WMesh`, con coordenadas de textura (s, t) por vértice y 12 triángulos. Gira alrededor de su eje vertical a ω grados/s ($\theta \mathrel{+}= \omega\,\Delta t$, independiente de los FPS).
- **Transformaciones afines:** cada cara tiene una pose $[R \mid t]$ (`cv::Affine3d`) respecto del objeto, y el objeto gira con $R_y(\theta)$. La cámara usa la convención de OpenCV (y hacia abajo).
- **Proyección pinhole:** con un ángulo de visión vertical de 30°,
  $$f = \frac{H/2}{\tan 15^\circ}, \qquad s\,[u, v, 1]^T = K\,[R \mid t]\,[X, Y, Z, 1]^T$$
  - Para la ventana de 1280×720, f = 1343,5 px.
  - Cada cara plana se proyecta con una homografía $H = K\,[r_1\ r_2\ t']\,A$.
- **Mapeo de texturas:** el píxel (u, v) va a $s = (u + \tfrac12)/W$ y $t = (v + \tfrac12)/H$. La GPU interpola (s/Z, t/Z, 1/Z) con corrección de perspectiva.
- **Verificación (T33 y T37):** se proyectan las esquinas del plano con K y la pose que informa VTK y se buscan en el render real. El error es de 1,81 px de frente, 2,45 px con el objeto girado 35° y 1,94 px con la cámara oblicua.
- **Recorte al girar:** un volumen invisible que encierra lo que barre el objeto evita que los planos de recorte corten el plano o el prisma.

![VTK en la pantalla real](../../figuras/etapa3_captura_pantalla_prisma_intel.png)

*Figura 6. Prisma texturizado con el video procesado en la ventana VTK real del portátil (1280×720, dibujando la Intel). Fuente: `resultados/etapa3/captura_pantalla_prisma_intel.png`.*

### 9.5 VTK, Optimus y PRIME

*Tabla 7. Pantalla real con los primeros 150 fotogramas de `vtest.avi` (768×576) y ventana VTK de 1280×720. Proceso = mediana del pipeline; FPS de presentación = FPS reales del bucle completo que informa la app. Fuente: [`resultados/etapa3/app_pantalla.txt`](../../evidencias/resultados/etapa3/app_pantalla.txt).*

| Configuración | Pipeline | Proceso (ms) | Bucle completo (ms) → FPS de presentación |
|---|---|---|---|
| Sin ventanas | CPU | 32,99 | 34,94 → 28,6 |
| Sin ventanas | OpenCL | 2,14 | 3,83 → 261,4 |
| VTK plano, dibuja la Intel (por defecto) | CPU | 33,11 | 55,71 → 18,0 |
| VTK plano, dibuja la Intel (por defecto) | OpenCL | **13,26** | 39,23 → 25,5 |
| VTK plano, dibuja la NVIDIA (PRIME) | OpenCL | **2,54** | 13,90 → **71,9** |
| VTK plano, PRIME sin vsync | OpenCL | 2,42 | 8,46 → 118,2 |

**Por qué cambia tanto según quién dibuja:**
- **Optimus por defecto:** en este portátil la ventana VTK (OpenGL) la dibuja la **Intel integrada**. La NVIDIA solo recibe ráfagas de trabajo OpenCL, el driver la baja a estados de energía P5 o P8 con PCIe gen1 o gen2, y el pipeline OpenCL pasa de 2,1 a 13 ms. Es el mismo efecto que se mide a ritmo de cámara.
- **Con PRIME** (`__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`), la NVIDIA procesa y dibuja, se mantiene en P0 y la vista llega a 72 FPS con vsync.
- **Costo de la escena 3D:** la copia a la textura cuesta 0,55–0,8 ms por fotograma.

![Latencia con y sin VTK](../../figuras/etapa3_grafica_latencia_con_y_sin_vtk.png)

*Figura 11. Latencia del bucle completo (mediana, ms) y FPS de presentación con y sin VTK, en la pantalla real y en las condiciones de la tabla 7. Fuente: `resultados/etapa3/app_pantalla.txt`.*

