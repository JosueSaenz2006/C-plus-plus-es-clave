# Eco Boceto: la app Android del proyecto

> **Rama:** `feat/eco-boceto-app-ui`, que sale de `649b0bb`.
>
> **Versión:** `1.2-eco-boceto` (código 3), con el control de calidad del 24 de noviembre de 2026.
>
> **Dónde se probó:** solo en el **emulador de Android 16 x86_64, que no tiene OpenCL**. No hay validación en un teléfono físico.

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

**Qué cambió:** solo la capa Java/XML (`activity_main.xml`, `MainActivity.java`, seis drawables, un selector de color, el ícono y el nombre en el manifiesto).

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
| Barra superior | Nombre **Eco Boceto**. **● EN DIRECTO**, solo si se procesó un fotograma en el último 1,5 s. Indicador compacto «FPS · backend». Íconos de ayuda (?) y de configuración avanzada |
| Centro | La cámara procesada. No lleva métricas encima de la escena |
| Barra inferior | Selector **Original / Eco Boceto**. **Estelas** de 0 a 8, que equivale a N − 1 capas. **↺** restablece el preset |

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

**Si negaste el permiso:** la app muestra «Para ver las estelas, Eco Boceto necesita la cámara. Toca aquí y elige Permisos → Cámara → Permitir. Luego vuelve a la app.»
1. Toca el aviso: se abre la información de la app.
2. Entra en **Permisos → Cámara → Permitir**.
3. Vuelve con Atrás: la cámara arranca sola.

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

Tres orígenes distintos. **Ninguno es una validación en un teléfono.**

| Origen | Disponible | Evidencia |
|---|---|---|
| **Cámara real** (webcam o teléfono) | No: el portátil no tiene webcam y no hay teléfono | — |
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
- El hilo principal solo actualiza el texto una vez por segundo, con las medianas de la ventana de 1 s, y revisa el indicador cada 0,5 s.

**Indicador EN DIRECTO:**
- se enciende solo si de verdad se procesó un fotograma en el último 1,5 s;
- se apaga al pausar;
- se apaga también si la cámara deja de entregar fotogramas con la app abierta (prueba `enDirectoSeApagaSiDejanDeLlegarFotogramas`).

**FPS medidos en el emulador:** de 12 a 22 FPS de presentación en las capturas, con la CPU del portátil (KVM, 4 vCPU) a 640×480. **No es el rendimiento de un teléfono.** El objetivo de unos 30 FPS queda por comprobar en un teléfono.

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
- La comparación en un teléfono con OpenCL está **pendiente**.

## 9. Resultados de las pruebas (24 de noviembre de 2026)

| Conjunto | Resultado |
|---|---|
| Escritorio, compilación limpia (OpenCV 4.14) | **45/45**, 0 avisos de compilación |
| Android, instrumentadas en el emulador Android 16 x86_64, sobre los APK finales | **22/22**: ProcesadorTest 9, CicloDeVidaTest 2, InterfazTest 10 y EfectoEnMovimientoTest 1. XML en `resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16.xml` |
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
| Movimiento | Estelas de 0, 117 y 245 px con 1, 5 y 9 capas; lo quieto no cambia |

**Defectos que encontraron las pruebas y se corrigieron en la 1.2:**
- la restauración del estado de los widgets pisaba los parámetros al recrear la actividad;
- el panel semitransparente dejaba ver la barra inferior.

**APK finales** (compilación limpia, en `android/app/build/outputs/apk/debug/` y copiados a `ENTREGA_PARTE_I/apk/` con su SHA-256):

| Archivo | Tamaño | Librerías |
|---|---|---|
| `app-arm64-v8a-debug.apk` | 27 715 753 bytes | solo `lib/arm64-v8a` |
| `app-x86_64-debug.apk` | 63 534 624 bytes | solo `lib/x86_64` |

Los dos tienen la etiqueta «Eco Boceto», la versión `1.2-eco-boceto` y ninguna ruta personal en `libestelas.so`.

## 10. Instalación del APK

**Qué APK usar:**
- `ENTREGA_PARTE_I/apk/app-arm64-v8a-debug.apk` es para un teléfono Android 7.0 o superior. Está compilado, pero **no se ha probado en un teléfono**.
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

**Del teléfono físico:**
- el APK arm64 nunca se instaló en un dispositivo;
- no hay FPS, OpenCL, temperatura ni batería medidos en un teléfono;
- no hay grabación con una cámara real.

**De la evidencia de movimiento:** viene de la cámara virtual del emulador (movimiento leve de una escena simulada) y de una secuencia sintética. El modo `videofile` del emulador no expone cámara en este equipo.

**FPS del emulador:** usan la CPU del portátil y no representan a un teléfono.

**Sin cámara detectada:** si el dispositivo no tiene cámara o ninguna entrega imagen, la app queda en negro con EN DIRECTO apagado. No muestra un aviso propio para ese caso.

**Interfaz:** solo en español. Los íconos son los de la plataforma Android.

## 12. Correspondencia con la rúbrica y la guía

| Requisito | Dónde está en la app | Estado |
|---|---|---|
| App móvil en C++ nativo con JNI | `Procesador` → `native-lib.cpp` → `ProcesadorAndroid` → `EcoBoceto.cpp` | EMULADOR; TELÉFONO pendiente |
| Original, efecto final y pasos intermedios en el móvil | Selector Original / Eco Boceto; vistas «Original \| Estelas» y «Etapas del boceto» en el panel | EMULADOR |
| Efecto temporal en tiempo real | Estelas en directo con la cámara virtual del emulador y en la secuencia sintética (sección 6) | EMULADOR |
| Kernel propio con tamaño y peso controlables | Panel: «Kernel DoG k» y «Peso del kernel DoG» | EMULADOR |
| Cuatro filtros de clase | Panel: CLAHE, mediana, bilateral y dilatación | EMULADOR |
| Saturar la carga en tiempo real | Panel: kernel DoG k (3–31) y bilateral d (0–25) | EMULADOR |
| Comparación de ms entre CPU y OpenCL | Interruptor OpenCL, «Benchmark CPU vs OpenCL» e indicador del backend real | EMULADOR (solo CPU); OpenCL móvil pendiente |
| ms, RAM y recursos del sistema | Panel → Rendimiento, más el registro CSV por segundo | EMULADOR |
| Demostración en vivo | Abre directamente en Eco Boceto con la cámara | EMULADOR; en vivo, pendiente del teléfono |
