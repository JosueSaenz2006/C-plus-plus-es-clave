# Eco Boceto: la app Android del proyecto

> **Ramas:** la 1.2 en `feat/eco-boceto-app-ui` (sale de `649b0bb`); la 1.3 en `feat/eco-boceto-camera-switch`.
>
> **Versión:** `1.3-eco-boceto` (código 4). Sobre la 1.2 agrega:
> - el cambio entre la cámara trasera y la frontal (sección 13);
> - las correcciones finales: recuperación ante fallos de cámara y barra superior (sección 15).
>
> **Dónde se probó:**
> - en el **emulador de Android 16 x86_64**, que no tiene OpenCL;
> - en un **Samsung Galaxy A56 físico** (Android 17), donde funciona en la CPU: OpenCV no encontró un runtime OpenCL utilizable (sección 14).

## 1. Qué es

**El efecto:** Eco Boceto convierte la cámara del teléfono en un boceto a lápiz en directo, y todo lo que se mueve deja estelas dibujadas. Es el efecto de estelas inspirado en el movimiento de los videos de Fernanfloo, el mismo del proyecto de escritorio.

**Uso:** al abrirla, la app pide el permiso de cámara y arranca directamente en el efecto. No hay que grabar, subir ni procesar un video antes.

**Funciona sin conexión:** no usa internet, cuentas, publicidad, servicios externos ni modelos de IA. Todo se procesa en el teléfono.

## 2. Arquitectura: el procesamiento no cambió

```
Camera2 (JavaCamera2View, hilo de la cámara)
  → MainActivity.onCameraFrame
  → Procesador.procesar        (JNI: direcciones de cv::Mat + int[17] de parámetros)
  → ProcesadorAndroid (C++)    (RGBA ↔ BGR, vistas, tiempos)
  → EcoBocetoT<Mat | UMat>     (el mismo EcoBoceto.cpp del escritorio)
  → vista RGBA → pantalla
```

**Qué cambió:** solo la capa Java/XML (`activity_main.xml`, `MainActivity.java`, siete drawables, un selector de color, el ícono y el nombre en el manifiesto).

**Qué no cambió:** la capa nativa y el algoritmo del efecto. Los filtros no se reimplementaron en Java.

**Cómo se comunican interfaz y cámara:** la interfaz solo reemplaza el arreglo de parámetros, y el hilo de la cámara lee el último en cada fotograma. Se conservan:
- la reutilización de matrices y búferes;
- el historial temporal;
- el procesamiento fuera del hilo principal;
- la liberación en `onDestroy`;
- la detección de OpenCL con respaldo en la CPU.

## 3. Diseño de la interfaz

**Criterios:**
- la cámara procesada ocupa la pantalla;
- fondo oscuro y texto blanco de alto contraste;
- solo widgets de la plataforma, sin dependencias nuevas;
- ninguna animación decorativa;
- idioma: español.

**Pantalla principal:**

| Zona | Contenido |
|---|---|
| Barra superior | Nombre **Eco Boceto**. **● EN DIRECTO**, solo si se procesó un fotograma en el último 1,5 s. Indicador compacto «FPS · backend», que se recorta con «…» si falta espacio. Íconos de ayuda (?) y de configuración avanzada, siempre enteros |
| Centro | La cámara procesada. No lleva métricas encima de la escena |
| Barra inferior | Selector **Original / Eco Boceto**. **Estelas** de 0 a 8, que equivale a N − 1 capas. **Botón de cámara** (trasera / frontal), solo si el teléfono tiene las dos. **↺** restablece el preset |

**Preset al abrir y al tocar ↺:**
- 5 capas (4 estelas);
- Δ = 2 fotogramas;
- peso del fotograma actual 20 %;
- peso del kernel DoG g = 1,0;
- modo eco con boceto.

Son los valores por defecto del núcleo C++. ↺ no cambia el backend CPU/OpenCL ni dispara una recaptura del fondo.

**Panel avanzado** (ícono de ajustes; a la derecha en horizontal, abajo en vertical): las 22 funciones académicas, con los mismos rangos que las barritas del escritorio.
- Modo: Eco + boceto o Siluetas (interciclo).
- Vista: Estelas, Original, Original | Estelas o Etapas del boceto.
- Interruptores: OpenCL (GPU), Efecto y Boceto.
- Eco: capas N, separación Δ y peso del fotograma actual.
- Kernel DoG propio: tamaño k y peso g.
- Filtros: CLAHE, mediana, bilateral y dilatación.
- Trazo: umbral τ y color bajo el trazo.
- Botones: «Recapturar fondo (siluetas)» y «Benchmark CPU vs OpenCL».
- **Rendimiento:** FPS, ms por parte, JNI, extremo a extremo, CPU del proceso, RAM, estado térmico, batería y dispositivo OpenCL. Tocar el indicador compacto lleva a esta sección.

**Botón Atrás:**
- cierra primero el informe del benchmark;
- después, el panel avanzado;
- con la ayuda abierta, cierra la ayuda;
- sin nada abierto, sale de la app.

Desde Android 13 se usa `OnBackInvokedDispatcher`, registrado solo mientras hay algo que cerrar; en versiones anteriores, `onBackPressed`.

## 4. Manual de usuario

1. Concede el permiso de cámara cuando la app lo pida.
2. Apoya el teléfono en un lugar estable: un soporte o una superficie.
3. Colócate frente a la cámara, a uno o dos metros.
4. Muévete: lo que se mueve deja estelas dibujadas a lápiz.
5. Ajusta la cantidad de estelas con la barra inferior: 0 = sin estelas, 8 = las más largas.
6. Toca «Original» para ver la imagen sin efecto y «Eco Boceto» para volver.
7. Explora las opciones avanzadas con el ícono de ajustes. Atrás o ✕ las cierran.
8. Con el botón de cámara, junto a ↺, cambia entre la trasera y la frontal. La frontal se ve en espejo, como un selfie, y las estelas empiezan de cero con la cámara nueva.

**Si negaste el permiso:** la app muestra «Para ver las estelas, Eco Boceto necesita la cámara. Toca aquí y elige Permisos → Cámara → Permitir. Luego vuelve a la app.»
1. Toca el aviso: se abre la información de la app.
2. Entra en **Permisos → Cámara → Permitir**.
3. Vuelve con Atrás: la cámara arranca sola.

**Si la cámara no envía imágenes** (por ejemplo, porque otra app la ocupa):
- a los 8 s la app avisa y prueba una vez la otra cámara;
- si tampoco responde, muestra «La cámara no envía imágenes. Cierra otras apps que puedan estar usándola y vuelve a abrir Eco Boceto.»;
- los ajustes del efecto se conservan.

**Por qué conviene una cámara fija:** con la cámara quieta, solo lo que se mueve deja estela. Si el teléfono se mueve, también el fondo deja estelas.

**Lo que el efecto no hace:** no reconoce personas. Dibuja los bordes de todo lo que cambia entre fotogramas.

## 5. Capturas reales de la interfaz (EMULADOR, no teléfono)

Emulador de Android 16 x86_64 con su cámara virtual y sin OpenCL, 24 de noviembre de 2026.

| Vertical | Horizontal |
|---|---|
| ![Principal, vertical](../resultados/app_eco_boceto/emulador/01_principal_vertical.png) | ![Principal, horizontal](../resultados/app_eco_boceto/emulador/04_principal_horizontal.png) |
| ![Ayuda, vertical](../resultados/app_eco_boceto/emulador/02_ayuda_vertical.png) | ![Ayuda, horizontal](../resultados/app_eco_boceto/emulador/05_ayuda_horizontal.png) |
| ![Panel avanzado, vertical](../resultados/app_eco_boceto/emulador/03_panel_avanzado_vertical.png) | ![Panel avanzado, horizontal](../resultados/app_eco_boceto/emulador/06_panel_avanzado_horizontal.png) |

*Figura A1. Pantalla principal, ayuda y panel avanzado en las dos orientaciones. Fuente: `resultados/app_eco_boceto/emulador/`.*

| Diálogo del sistema | Permiso negado: aviso | Al tocar el aviso | Permiso concedido |
|---|---|---|---|
| ![Solicitud](../resultados/app_eco_boceto/emulador/07_permiso_solicitud_vertical.png) | ![Aviso](../resultados/app_eco_boceto/emulador/08_permiso_negado_aviso_vertical.png) | ![Ajustes](../resultados/app_eco_boceto/emulador/09_permiso_ajustes_de_la_app.png) | ![Recuperado](../resultados/app_eco_boceto/emulador/10_permiso_recuperado_vertical.png) |

*Figura A2. Flujo real de permiso negado en el emulador, ejecutado con `adb`:*
1. *se revocó el permiso y se abrió la app;*
2. *se pulsó «Don't allow»;*
3. *se tocó el aviso, que abrió la información de la app;*
4. *se concedió el permiso y se volvió con Atrás.*

*Resultado: EN DIRECTO volvió y no hubo cierres inesperados.*

## 6. El efecto con movimiento: evidencia y su origen

Cuatro orígenes distintos. Solo el primero es una cámara real.

| Origen | Disponible | Evidencia |
|---|---|---|
| **Cámara real del teléfono** (Galaxy A56) | Sí, sin grabación | El estudiante verificó a simple vista, el 24/11/2026, que las estelas siguen el movimiento de sus brazos con las dos cámaras. No se registró su imagen, así que no hay archivo (sección 14) |
| **Webcam del portátil** | No: el portátil no tiene webcam | — |
| **Cámara virtual del emulador** (`-camera-back emulated`) | Sí. La escena simulada tiene un leve movimiento propio | Grabación de pantalla de 28 s de la app real (Camera2 → JNI → C++), cambiando las estelas en directo: preset 4 → 0 → 8 → ↺ → Original |
| **Secuencia sintética de prueba** | Sí | Prueba automática `EfectoEnMovimientoTest`: una figura que se mueve 16 px por fotograma, procesada por `Procesador.procesar` (la misma capa nativa que la cámara) con 1, 5 y 9 capas |

**Intento con un video como cámara:** el emulador anuncia `-camera-back videofile:<archivo>`. Con este emulador (versión 37.3.10, imagen de Android 16), Android no vio ninguna cámara («Number of camera devices: 0»), ni siquiera con `-feature VideoPlayback`. Por eso ese modo no se usó, y no se tocó la configuración del AVD.

![Cámara virtual del emulador: 4, 0 y 8 estelas y Original](../resultados/app_eco_boceto/movimiento/camara_virtual_emulador_estelas_0_8_original.png)

*Figura A3. **Cámara virtual del emulador**, app Eco Boceto real. Con 4 y con 8 estelas los contornos que se mueven dejan copias grises desplazadas; con 0 estelas quedan nítidos; «Original» es la imagen sin efecto. Fuente: [`camara_virtual_emulador_estelas.mp4`](../resultados/app_eco_boceto/movimiento/camara_virtual_emulador_estelas.mp4) (28 s, rotulado).*

![Secuencia sintética: estela con 1, 5 y 9 capas](../resultados/app_eco_boceto/movimiento/secuencia_sintetica_N1_N5_N9.png)

*Figura A4. **Secuencia sintética de prueba** procesada por la capa nativa de la app en el emulador.*
- *Estela medida: **0, 117 y 245 px** con N = 1, 5 y 9.*
- *Valores esperados: (N − 1) × Δ × 16 = 0, 128 y 256 px, menos los 12 px de margen de la medición.*
- *Las franjas fijas salen idénticas con 1 y con 9 capas: lo quieto no deja estela.*

*Fuente: [`secuencia_sintetica_estelas.mp4`](../resultados/app_eco_boceto/movimiento/secuencia_sintetica_estelas.mp4) (11,25 s, rotulado, con la entrada al lado).*

## 7. Funcionamiento en tiempo real

**Hilos:**
- La cámara entrega y procesa cada fotograma en su propio hilo.
- El hilo principal solo actualiza el texto una vez por segundo, con las medianas de la ventana de 1 s. Cada 0,5 s revisa el indicador y la vigilancia de la cámara (sección 15).

**Indicador EN DIRECTO:**
- se enciende solo si de verdad se procesó un fotograma en el último 1,5 s;
- se apaga al pausar;
- se apaga también si la cámara deja de entregar fotogramas con la app abierta (prueba `enDirectoSeApagaSiDejanDeLlegarFotogramas`).

**FPS medidos en el emulador:** de 12 a 22 FPS de presentación en las capturas, con la CPU del portátil (KVM, 4 vCPU) a 640×480. **No es el rendimiento de un teléfono.**

**FPS medidos en el Galaxy A56** (CPU, 480×640; sección 14): 29,7 FPS en la 1.2. En la 1.3, 29,4 FPS con la trasera y 23,8 con la frontal.

**Configuración:**
- se conserva al pausar y reanudar (prueba `pausaYReanudacionConservanLaConfiguracion`) y al girar, porque la actividad no se recrea;
- al recrear la actividad, vuelve del estado guardado.

**Detalle de implementación:** los controles con id no restauran su propia posición (`saveEnabled="false"`). Si lo hicieran, sus listeners pisarían los parámetros restaurados; ese defecto lo encontraron las pruebas.

## 8. CPU frente a OpenCL

**Cómo se elige:** el interruptor OpenCL solo se habilita si OpenCV encuentra un dispositivo OpenCL.

**El indicador compacto muestra el backend que de verdad procesó:**
- «CPU»;
- «OpenCL»;
- «CPU (OpenCL pedido, no disponible)».

No se simula aceleración por GPU.

**En el emulador** no hay OpenCL: todo corre en la CPU.

**Comparación medida:**
- En el escritorio con la RTX 3060: de 6,7× a 14,0× (informe, §9.2).
- En la app, el botón «Benchmark CPU vs OpenCL» mide sobre los últimos fotogramas de la cámara.
- En el Galaxy A56, OpenCV no encontró OpenCL. La app y su benchmark midieron solo la CPU (sección 14).
- La comparación CPU/OpenCL en un móvil sigue sin hacerse: hace falta un teléfono con OpenCL utilizable.

## 9. Resultados de las pruebas (24 de noviembre de 2026)

| Conjunto | Resultado |
|---|---|
| Escritorio, compilación limpia (OpenCV 4.14) | **45/45**, 0 avisos de compilación |
| Android, instrumentadas en el emulador Android 16 x86_64, sobre los APK finales | **22/22** al cierre de la 1.2 (tras **17/17** en su primera versión): ProcesadorTest 9, CicloDeVidaTest 2, InterfazTest 10 y EfectoEnMovimientoTest 1. XML en `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16.xml` |
| Android 1.3, emulador con cámara trasera y frontal | **27/27** con el cambio de cámara: las 22 anteriores y CambioDeCamaraTest 5 (sección 13). Escritorio repetido: 45/45 |
| Android 1.3 final, con las correcciones de la sección 15 | **31/31** en el emulador con dos cámaras: CambioDeCamaraTest 8, InterfazTest 11, ProcesadorTest 9, CicloDeVidaTest 2 y EfectoEnMovimientoTest 1. Escritorio repetido: 45/45. XML en `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml`.<br>**Primera corrida: 30/31.** Falló `atrasCierraInformePanelYAyudaAntesDeSalir`, una prueba que ya existía. La tecla Atrás llegó mientras se cerraba la ventana de la ayuda, sin ninguna ventana con el foco, y Android la descartó (`no window has focus` en el logcat). Ahora la prueba espera a que la actividad recupere el foco. |
| Permiso negado en el sistema real | Verificado con `adb` (figura A2) |

**Qué comprueban las pruebas de la interfaz y del movimiento:**

| Aspecto | Qué se verifica |
|---|---|
| Al abrir | Preset validado, Eco Boceto marcado y panel técnico oculto |
| Controles principales | Original / Eco Boceto, estelas y ↺, que no toca el backend ni el fondo |
| Panel avanzado | Las 22 funciones; sus cambios se reflejan en la barra principal |
| Atrás | Cierra informe, panel y ayuda, en ese orden, antes de salir de la app |
| EN DIRECTO | Se enciende con fotogramas; se apaga en pausa y también si la cámara se detiene con la app abierta |
| Backend real | Sin OpenCL, el interruptor queda inactivo y pedir OpenCL muestra «CPU (OpenCL pedido, no disponible)» |
| Permiso | Está declarado; concedido, no hay aviso; negado, el aviso explica cómo recuperarlo y abre los ajustes |
| Ayuda | Se abre y cubre los pasos |
| Pausa, reanudación, giro y recreación | Conservan la configuración y lo que muestra la interfaz; el panel se reacomoda en vertical y en horizontal |
| Barra superior y botones | Con el texto más largo del indicador y EN DIRECTO encendido, ayuda, ajustes, cámara y ↺ quedan enteros y responden, en vertical y en horizontal |
| Cambio de cámara | Parámetros conservados, procesador nuevo, doble toque, 10 cambios, pausa y recreación (sección 13) |
| Recuperación | Sin imagen: un solo intento con la otra cámara y después el aviso fijo; la pausa lo cancela; sin permiso no es avería (sección 15) |
| Movimiento | Estelas de 0, 117 y 245 px con 1, 5 y 9 capas; lo quieto no cambia |

**Defectos que encontraron las pruebas y se corrigieron en la 1.2:**
- la restauración del estado de los widgets pisaba los parámetros al recrear la actividad;
- el panel semitransparente dejaba ver la barra inferior.

**APK finales** (compilación limpia, en `android/app/build/outputs/apk/debug/` y copiados a `ENTREGA_PARTE_I/apk/` con su SHA-256):

| Archivo | Tamaño | Librerías |
|---|---|---|
| `app-arm64-v8a-debug.apk` | 27 716 802 bytes | solo `lib/arm64-v8a` |
| `app-x86_64-debug.apk` | 63 535 673 bytes | solo `lib/x86_64` |

Los dos tienen la etiqueta «Eco Boceto» y la versión `1.3-eco-boceto`. El SHA-256 del APK arm64 final es `78abac0d…12f0fc6d`.

## 10. Instalación del APK

**Qué APK usar:**
- `ENTREGA_PARTE_I/apk/app-arm64-v8a-debug.apk` es para un teléfono Android 7.0 o superior. Se probó en un Samsung Galaxy A56 (sección 14).
- `ENTREGA_PARTE_I/apk/app-x86_64-debug.apk` es **solo para el emulador**.

**Con adb:**
```bash
adb install -r ENTREGA_PARTE_I/apk/app-arm64-v8a-debug.apk     # teléfono con depuración USB
adb install -r ENTREGA_PARTE_I/apk/app-x86_64-debug.apk        # emulador x86_64
```

**Sin adb:** copia el APK al teléfono, ábrelo y permite instalar apps de origen desconocido.

**Firma:** son compilaciones de depuración, no versiones firmadas para una tienda.

**Para compilar:** ver `ENTREGA_PARTE_I/GUIA_INSTALACION.md`.

## 11. Limitaciones pendientes

**Del teléfono físico** (Galaxy A56; sección 14):
- solo se probó un modelo;
- OpenCL no está disponible en él (`haveOpenCL()=0`), así que no hay comparación CPU/OpenCL en un móvil;
- la frontal entrega menos FPS que la trasera (23,8 frente a 29,4), y la causa no está medida;
- el espejo, las estelas y el giro los verificó el estudiante a simple vista, sin grabación: no hay archivo que los respalde.

**Recuperación de la cámara:**
- El fallo real de una cámara no se pudo provocar en el teléfono sin otras apps. Se probó en el emulador simulando la avería (sección 15).
- En el A56 solo se comprobó que la recuperación no salta en los cambios normales.
- Una cámara que tarde más de 8 s en arrancar se tomaría como averiada.

**Barra superior:**
- En pantallas angostas y en vertical, el indicador se ve recortado (por ejemplo, «29 FPS…»).
- Con el APK final, la vertical se comprobó en el emulador, con la prueba `botonesEnterosEnVerticalYHorizontal`. En el A56 solo se comprobó la horizontal, porque el teléfono estaba apoyado así.

**De la evidencia de movimiento:** viene de la cámara virtual del emulador (movimiento leve de una escena simulada) y de una secuencia sintética. El modo `videofile` del emulador no expone cámara en este equipo.

**FPS del emulador:** usan la CPU del portátil y no representan a un teléfono.

**Sin cámara:** si ninguna cámara entrega imagen, la app muestra un aviso fijo (sección 15). No se probó un dispositivo sin ninguna cámara.

**Interfaz:** solo en español. Los íconos son los de la plataforma Android.

## 12. Correspondencia con la rúbrica y la guía

| Requisito | Dónde está en la app | Estado |
|---|---|---|
| App móvil en C++ nativo con JNI | `Procesador` → `native-lib.cpp` → `ProcesadorAndroid` → `EcoBoceto.cpp` | EMULADOR; TELÉFONO (Galaxy A56, CPU) |
| Original, efecto final y pasos intermedios en el móvil | Selector Original / Eco Boceto; vistas «Original \| Estelas» y «Etapas del boceto» en el panel | EMULADOR; TELÉFONO (Original / Eco Boceto con las dos cámaras) |
| Efecto temporal en tiempo real | Estelas en directo con la cámara virtual del emulador y en la secuencia sintética (sección 6) | EMULADOR; TELÉFONO, verificado a simple vista por el estudiante |
| Kernel propio con tamaño y peso controlables | Panel: «Kernel DoG k» y «Peso del kernel DoG» | EMULADOR |
| Cuatro filtros de clase | Panel: CLAHE, mediana, bilateral y dilatación | EMULADOR |
| Saturar la carga en tiempo real | Panel: kernel DoG k (3–31) y bilateral d (0–25) | EMULADOR |
| Comparación de ms entre CPU y OpenCL | Interruptor OpenCL, «Benchmark CPU vs OpenCL» e indicador del backend real | EMULADOR y TELÉFONO: solo CPU, porque ninguno tiene OpenCL utilizable. La comparación con GPU es la del escritorio |
| ms, RAM y recursos del sistema | Panel → Rendimiento, más el registro CSV por segundo | EMULADOR; TELÉFONO (registros de la 1.2 y la 1.3) |
| Demostración en vivo | Abre directamente en Eco Boceto con la cámara | Lista en el Galaxy A56; la fecha la fija el docente |

## 13. Eco Boceto 1.3: cambio de cámara

**Qué hace:**
- **Dónde está:** un botón con un ícono propio (una cámara con dos flechas), junto a ↺.
- **Cuándo aparece:** solo si Camera2 encuentra una cámara trasera y una frontal.
- **Qué cambia:** alterna entre las dos sin cambiar ningún parámetro del efecto.

**Secuencia del cambio** (`MainActivity.cambiarCamara`), con las funciones de ciclo de vida que ya existían:
1. Desactiva el botón y apaga EN DIRECTO: este vuelve solo con fotogramas de la cámara nueva.
2. `camara.disableView()` detiene la captura y espera el fotograma en curso.
3. Con el hilo de la cámara detenido, se crea un `Procesador` nativo nuevo y se libera el anterior. El historial del eco empieza vacío y no mezcla estelas de las dos cámaras. Los parámetros siguen en Java.
4. `camara.setCameraIndex(CAMERA_ID_FRONT o CAMERA_ID_BACK)`.
5. `camara.enableView()`.
6. El botón vuelve a estar activo al segundo.

**Protecciones:**
- No se cambia de cámara durante un benchmark, y una segunda pulsación durante el cambio se ignora.
- La cámara elegida se guarda con el estado de la actividad, así que sobrevive a la pausa, el giro y la recreación.

**Espejo:**
- OpenCV rota la imagen de la frontal (`CameraBridgeViewBase.getFrameRotation`) pero no la invierte. La app aplica `Core.flip(rgba, rgba, 1)` una sola vez, antes de procesar: no hay doble inversión.
- Las etiquetas de la vista «Etapas» se dibujan después, así que se leen bien.
- Las ecuaciones del efecto no cambian.

**Registro:** el CSV por segundo agrega la columna `camara` (`trasera` o `frontal`).

**Referencias del docente usadas** (archivos exactos):
- **Tutorial:** `VISION-MATERIAL/MATERIAL DE CLASE/Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (título interno «Visión por computador en Android con OpenCV y OpenCL», versión 1.1). Su sección Android usa `org.opencv.android.JavaCameraView` en el layout y una actividad con `CameraBridgeViewBase.CvCameraViewListener2`, `setCvCameraViewListener`, `enableView`, `onCameraFrame` y `getCameraViewList`. Es el patrón de Eco Boceto, pero **no incluye cambio de cámara**.
- **Ejemplos de clase en Descargas:** `Ejemplo-2-Conformación-Imágenes-Escala-Grises-Video-OpenCV`, `Ejemplo-3-Espacio-Color-HSV-Binarización-por-Umbral-de-Color-OpenCV` y `Ejemplo-8-Operador-Canny-OpenCV`, y los `.zip` de los ejemplos 4 a 7. Son C++ de escritorio y se revisaron, pero no tienen Android ni cámara.
- **Carpeta completa del docente:** no estaba en Descargas cuando se hizo este cambio.

**Interfaz de OpenCV 4.14 usada** (biblioteca local, sin modificar), en `OpenCV-android-sdk/sdk/java/src/org/opencv/android/`:
- `CameraBridgeViewBase.java`: `setCameraIndex`, `CAMERA_ID_BACK = 99`, `CAMERA_ID_FRONT = 98` y la rotación de la frontal.
- `JavaCamera2View.java`: elige la cámara por `LENS_FACING`, no por un número, así que no supone identificadores fijos.

**Aporte propio asistido por IA:**
- el botón y su ícono;
- `cambiarCamara()`;
- el espejo;
- la consulta de cámaras con `CameraManager`;
- la cámara en el estado guardado;
- la columna `camara`;
- la recuperación ante fallos y la corrección de la barra superior (sección 15);
- las 5 pruebas de `CambioDeCamaraTest` del cambio de cámara:
  - el botón solo aparece con dos cámaras;
  - el cambio conserva los parámetros, renueva el procesador y apaga y vuelve a encender EN DIRECTO;
  - un doble toque cambia una sola vez;
  - 10 cambios sin cierres ni acumulación de memoria (menos de 60 MB);
  - la pausa y la recreación conservan la cámara.

## 14. Teléfono físico: Samsung Galaxy A56

**Equipo:** Android 17, Exynos 1580, GPU Xclipse 540.

**Cómo se probó:** con `adb` y solo Eco Boceto. Los resultados de cada versión están en carpetas separadas:

| Versión | Resultados | Carpeta |
|---|---|---|
| 1.2 | 13,4 min en CPU: 29,7 FPS, 21,0 ms nativo, 32,7 ms de extremo a extremo, 271 MB de RAM y estado térmico máximo «leve». Benchmark de la app a 640×480: 18,45 ms | `resultados/app_eco_boceto/telefono_fisico/` |
| 1.3 | Trasera: 29,4 FPS, 20,1 ms nativo y 29,9 ms de extremo a extremo. Frontal: 23,8 FPS, 22,8 ms y 33,0 ms. 10 cambios de cámara: 10 de 10 con EN DIRECTO, memoria sin acumularse (PSS de 210,4 a 202,5 MB) y 0 cierres | `resultados/app_eco_boceto/telefono_fisico_1.3/` |

**OpenCL:** el fabricante publica `libOpenCL.so` y la app la declara. Aun así, OpenCV 4.14 no encontró un runtime utilizable: **no hay aceleración GPU en este teléfono**, y la app lo indica.

**Comprobaciones visuales del estudiante** (24/11/2026):
- **Cómo:** a simple vista, sin grabación ni capturas de su imagen, con la 1.3 anterior a las correcciones de la sección 15.
- **Resultado:**
  - el espejo de la frontal es correcto;
  - las estelas siguen el movimiento de sus brazos con las dos cámaras;
  - vertical y horizontal se ven bien con las dos cámaras;
  - el ícono de ajustes se ve y responde.

**1.3 final en el teléfono** (APK `78abac0d…12f0fc6d`, 24/11/2026):
- **Instalación:** solo Eco Boceto, para el usuario principal. El permiso de cámara se conservó.
- **Cómo se comprobó:** sin imágenes, con la estructura de la interfaz de la app (`uiautomator`) y su registro CSV.
- **Barra superior, en horizontal:** ayuda, ajustes, indicador, cámara y ↺, enteros dentro de los 2340 px de ancho.
- **4 cambios de cámara:**
  - EN DIRECTO volvió a los 2,4 s cada vez y seguía encendido 10 s después, sin el aviso de cámara;
  - el registro muestra solo esos cuatro cambios (trasera 33 s → frontal 37 → trasera 20 → frontal 21 → trasera 44), así que la recuperación no se disparó en un cambio normal.
- **Rendimiento de esta comprobación breve** (155 s en horizontal, 640×480): trasera 24,1 FPS, 22,2 ms nativo, 31,6 ms de extremo a extremo y 231 MB de RAM; frontal 23,8 FPS, 24,7 ms nativo, 34,4 ms de extremo a extremo y 240 MB de RAM. Estado térmico «ninguno». Escena, luz y orientación son distintas de las de la sesión anterior, así que no se compara con ella. Registro: `telefono_fisico_1.3/registro_20261124_195314.csv`.
- **Pendiente:** que el estudiante mire en vertical, con el APK final, que el ícono de ajustes quede entero.

## 15. Correcciones finales de la 1.3

### Recuperación ante fallos de cámara

`MainActivity.vigilarCamara` corre cada 0,5 s desde el latido de EN DIRECTO.

- **Qué vigila:** que la cámara entregue fotogramas, aunque la capa nativa falle al procesarlos. Así un error de procesamiento no se confunde con una cámara averiada.
- **Cuándo actúa:** pasan 8 s sin ningún fotograma con el permiso concedido, la cámara pedida y ningún benchmark en curso.
  - El plazo es el doble de lo que tarda un cambio en el Galaxy A56, unos 4 s.
  - Cuenta desde que se pide la cámara (`encenderCamara`).
- **Qué hace:**
  1. Avisa, por ejemplo «La cámara frontal no envía imágenes. Cámara trasera.», y prueba una sola vez la otra cámara (tras un cambio, la anterior). Usa el mismo `cambiarCamara` del botón: procesador nuevo y los mismos parámetros.
  2. Si tampoco llegan fotogramas, deja de intentar y muestra un aviso fijo en lugar de la pantalla negra: «La cámara no envía imágenes. Cierra otras apps que puedan estar usándola y vuelve a abrir Eco Boceto.»
  3. Cuando vuelven los fotogramas, el aviso desaparece solo.
- **Sin bucles:** tras ese intento no hay más cambios automáticos. Solo se reintenta si la persona vuelve a abrir la app o cambia de cámara con el botón.
- **Pausa:** la vigilancia va en el latido, que se cancela en `onPause`. No quedan intentos pendientes.
- **Permiso:** sin permiso no es una avería. Solo se ve el aviso del permiso (sección 4).

### Barra superior

- **Defecto:** en vertical en el Galaxy A56, el botón de ajustes quedaba medio fuera del borde derecho, aunque seguía respondiendo al toque.
  - La pantalla mide unos 384 dp de ancho y el contenido de la barra sumaba unos 407 dp.
  - Se ve en las capturas de la 1.2, en `resultados/app_eco_boceto/telefono_fisico/`.
- **Causa:** los márgenes de las barras del sistema y del recorte de la cámara ya se aplicaban con `WindowInsets`. El problema era el ancho del contenido.
- **Corrección:** el indicador «FPS · backend» ocupa el espacio que sobra y, si no alcanza, se recorta con «…». Ayuda y ajustes conservan sus 44 dp. No cambió nada más de la interfaz.
- **Lo que se ve:** en vertical, con EN DIRECTO encendido, el indicador puede mostrarse como «29 FPS…». El detalle completo sigue en el panel (Rendimiento) y en horizontal.

### Pruebas nuevas

Las cuatro corren en el emulador con dos cámaras:

| Prueba | Qué comprueba |
|---|---|
| `sinImagenPruebaUnaVezLaOtraCamaraYLuegoAvisa` | Sin imagen, la app pasa a la otra cámara con los mismos parámetros; si sigue sin imagen, aparece el aviso fijo; durante una espera completa más no hay otro cambio; al volver los fotogramas, el aviso desaparece |
| `pausarCancelaLaRecuperacionPendiente` | Si la app se pausa antes de cumplirse la espera, no cambia de cámara ni avisa; al volver, sigue con la misma cámara |
| `sinPermisoNoSeConfundeConUnFalloDeCamara` | La misma espera sin imagen no hace nada sin permiso y sí activa la recuperación con permiso |
| `botonesEnterosEnVerticalYHorizontal` | Ayuda, ajustes, cámara y ↺ quedan enteros y responden en las dos orientaciones, con el peor caso del indicador |

**Cómo se simula la avería:** se oculta la vista de la cámara. OpenCV solo la enciende si es visible, así que la app la pide y no recibe imagen. No hace falta código de prueba dentro de la app.

**Aporte propio asistido por IA:** la vigilancia, la recuperación, el aviso, la corrección de la barra y estas cuatro pruebas. No se añadieron dependencias ni código externo.
