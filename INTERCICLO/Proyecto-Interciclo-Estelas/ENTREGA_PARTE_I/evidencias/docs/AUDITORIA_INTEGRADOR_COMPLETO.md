# Auditoría del proyecto integrador completo (Partes I y II)

> Volver al [README](../../codigo/README.md) · Etapas: [2 OpenCL](ETAPA2_OPENCL.md) · [3 VTK](ETAPA3_VTK.md) · [4 Android](ETAPA4_ANDROID.md) · [Pruebas](PRUEBAS.md) · [Fundamento](FUNDAMENTO_TECNICO.md) · [Correspondencia con la clase](CORRESPONDENCIA_CLASE.md)

Visión Artificial · UPS Cuenca · Docente: Vladimir Robles Bykbaev · Período octubre 2026 – febrero 2027. Auditoría del sábado 21 de noviembre de 2026, sobre el commit `4ea4a13` de la rama `feat/integrador-etapa4-android`.

> **Actualización tras la Etapa 5** (21 de noviembre, rama `feat/integrador-etapa5-entrega-parte1`, sin commit hasta su revisión).
> - Hechas las tres mejoras P1: % de CPU en Android, peso del kernel DoG y APK por ABI.
> - Pruebas: 45 de 45 de escritorio con OpenCV 4.14 y 5.0, y 11 de 11 instrumentadas.
> - Preparados en [`docs/entrega/`](../../README.md):
>   - borrador del informe con referencias verificadas;
>   - estructura Web 2.0;
>   - guion del video en inglés y su traducción;
>   - guía de demostración;
>   - banco de 51 preguntas;
>   - matriz final;
>   - pendientes.
> - Siguen pendientes el teléfono, la webcam y las confirmaciones del profesor ([PENDIENTES.md](../../PENDIENTES.md)). La matriz vigente es [MATRIZ_CUMPLIMIENTO_PARTE_I.md](../../MATRIZ_CUMPLIMIENTO_PARTE_I.md); el resto de este documento conserva el estado previo como registro.

> **Nota del 24 de noviembre de 2026:** el teléfono ya no está pendiente. La app Eco Boceto 1.2 y 1.3 se probó en un Samsung Galaxy A56, solo en la CPU, porque OpenCV no encontró allí un runtime OpenCL utilizable; OpenCL en el móvil sigue sin verificarse. Resultados en [APP_ECO_BOCETO.md](APP_ECO_BOCETO.md), sección 14; la matriz vigente es [MATRIZ_CUMPLIMIENTO_PARTE_I.md](../../MATRIZ_CUMPLIMIENTO_PARTE_I.md).

Este documento revisa el proyecto **contra la guía oficial**, no contra lo que ya se hizo. No suma puntos ni predice notas. Para cada requisito dice qué está hecho, dónde está la evidencia y qué falta.

## 0. Categorías usadas

| Etiqueta | Significado |
|---|---|
| **VERIFICADO** | Implementado y verificado con ejecución real en el escritorio (CachyOS, i7-11370H, RTX 3060 Laptop) o con pruebas automáticas que pasan |
| **EMULADOR** | Verificado solo en el emulador de Android 16 (x86_64, sin OpenCL). **No equivale a una validación en un teléfono** |
| **TELÉFONO** | Falta probarlo en un teléfono físico: hasta hoy no se conectó ninguno |
| **DOCUMENTACIÓN** | Lo técnico está, pero falta documentarlo en el formato pedido o prepararlo para la sustentación |
| **NO IMPLEMENTADO** | No existe |

## 1. Estado global

| Entregable (según la guía) | Valor | Estado |
|---|---|---|
| Parte I · sistema | 15 puntos × factor individual de sustentación (0,0 a 1,0) | En el escritorio, completo y verificado. Android, implementado y verificado **solo en el emulador**: faltan el teléfono y OpenCL móvil |
| Parte I · informe (herramienta Web 2.0) y video-blog en inglés | 5 puntos | **NO IMPLEMENTADO.** Hay documentación técnica abundante que se puede reutilizar, pero no el informe académico ni el video. Solo hay 1 referencia académica y no hay declaración formal de uso de IA |
| Parte II · sistema (ASL, Shape Signature, FFT, ML, Telegram) | 15 puntos × factor individual | **NO IMPLEMENTADO** (0 %). Ni siquiera están confirmados el grupo, las 4 letras y la secuencia |
| Parte II · informe y video-blog | 5 puntos | **NO IMPLEMENTADO** |

**Conclusión:** la Parte I es la que vence ahora y está técnicamente avanzada. Le faltan cuatro cosas para estar completa:
1. el teléfono;
2. el informe;
3. el video;
4. la preparación de la defensa.

La Parte II es un proyecto aparte y no ha empezado. Terminar el filtro de estelas **no** termina el integrador.

Hallazgos que cambian prioridades:
1. **La demostración en vivo no tiene fecha confirmada.** La guía la pone en la «semana de revisión de exámenes interciclo», que podría caer antes del 30 de noviembre o en esa misma semana.
2. **No hubo ningún teléfono** en toda la Etapa 4.
3. **Hoy el portátil no tiene cámara:** no existe `/dev/video*` y `lsusb` no muestra ninguna. La demostración en vivo del escritorio necesita una.
4. **Al 20 de noviembre, AVAC no registraba ningún envío** en la actividad del integrador (documento de contexto). En el Boletín 2 hubo una entrega 22 minutos tarde.
5. **La nota del sistema se multiplica por el factor de sustentación.** Gran parte del código se escribió con asistencia de IA: hay que dominarlo línea por línea (sección 11).

## 2. Fuentes y fechas

### 2.1 Fuentes revisadas

| Fuente | Qué aporta | Observación |
|---|---|---|
| `~/Descargas/Guia-Proyecto-Integrador-Visión-Artificial-G9_.pdf` (15 páginas, autor V. Robles Bykbaev, creada el 1 de noviembre de 2026) | Requisitos y rúbricas de las Partes I y II | La versión anterior (`G9.pdf`, del 20 de octubre) tiene **el mismo contenido**: solo cambia el período del encabezado (abril–agosto 2026 a octubre 2026–febrero 2027) |
| `~/Descargas/Contexto_Maestro_Vision_por_Computador_UPS.md` (corte del 20 de noviembre) | Fechas de AVAC, clases, material de las Unidades 3 y 4 | Documento propio del estudiante. Sus enlaces a AVAC, Drive y Colab **no se abrieron** en esta auditoría |
| `MATERIAL DE CLASE/Tutorial-OpenCL-Parallel-Computing-OpenCV-v1.0.pdf` (38 páginas) | Escritorio, OpenCL, VTK y Android/JNI | Su «Parte II» (sockets y aplicaciones web) es solo un título: **no hay material local** para la comunicación Android ↔ servidor |
| Repositorio (`4ea4a13`) y `resultados/` | Código, pruebas y evidencias de las Etapas 1 a 4 | Inventario en la sección 9 |
| `C++/CODIGO VLADIMIR/` | Ejemplos 0 a 7 del docente (estructura, imágenes, video, HSV, ecualización, CLAHE con convolución, Gauss con Sobel, morfología) | Los ejemplos 8 a 11 (Canny, ruido, firma de forma, Hu) están en AVAC o Drive, **no en este equipo** |

### 2.2 Fechas

| Hito | Fuente | Estado |
|---|---|---|
| Cierre de la actividad del integrador en AVAC: **lunes 30 de noviembre de 2026, 23:59** | Documento de contexto: dato tomado de AVAC al 20 de noviembre | **Sin verificar en esta auditoría** (no se abrió AVAC). La guía asocia la Parte I con el interciclo |
| Demostración en vivo de la Parte I: «semana de revisión de exámenes interciclo» | Guía, Parte I | **Sin fecha en ninguna fuente.** Puede coincidir con la semana del 23 o del 30 de noviembre: hay que confirmarla ya |
| Entrega y demostración de la Parte II: «semana de revisión de exámenes finales» | Guía, Parte II | **Sin fecha.** Por el período lectivo, sería hacia el final (febrero de 2027): es una inferencia, no un dato |
| Qué se sube a AVAC el 30 de noviembre (código, enlace al informe Web 2.0, video) | — | **Sin verificar**: la descripción de la actividad no está en las fuentes locales |
| Puntaje del informe de la Parte I: «5 puntos», pero la tabla dice «Video-Blog en inglés (sobre 4 puntos)» | Guía | **Ambiguo**: conviene preguntarlo |

## 3. Rúbrica de la Parte I: cumplimiento por criterio

### 3.1 Proyecto (15 puntos)

| Criterio (peso) | Qué pide | Escritorio | Móvil | Evidencia | Falta |
|---|---|---|---|---|---|
| **1. Arquitectura multiplataforma (20 %)** | OpenCV con C++; corre en la GPU con OpenCL en escritorio y móvil, y en VTK en escritorio | **VERIFICADO**: OpenCL en la RTX 3060 (T26–T31, T42) y VTK (T32–T39, pantalla real) | **EMULADOR**: el núcleo C++ corre por JNI. OpenCL móvil: **TELÉFONO** (el emulador no tiene OpenCL) | `docs/ETAPA2_OPENCL.md`, `ETAPA3_VTK.md`, `ETAPA4_ANDROID.md` | Un teléfono con OpenCL expuesto a las apps. Si el teléfono no lo tiene, la parte móvil del criterio queda incompleta: se documenta, no se simula |
| **2. Calidad y diseño del efecto (25 %)** | Convoluciones (`filter2D`) y operaciones a nivel de píxel; kernel justificado; al menos 4 filtros de clase y el propio | **VERIFICADO**: kernel DoG propio con `filter2D` (suma cero, aproxima el LoG); CLAHE, mediana, bilateral y dilatación; rampa de trazo, papel y eco por píxel (T17–T25) | **EMULADOR**: el mismo núcleo, con salida idéntica (T40, diferencia 0) | `FUNDAMENTO_TECNICO.md` A.2–A.4; `resultados/etapa1_*` | **DOCUMENTACIÓN**: la justificación existe, pero no en el informe académico y sin referencias |
| **3. Benchmark OpenCL / T-API (25 %)** | `cv::UMat` y `cv::Mat` dinámicos; saturar la carga en tiempo real; ms en pantalla; superioridad de la GPU sobre la CPU; controles en la interfaz **móvil y de escritorio** | **VERIFICADO**: barritas de kernel (3–31), bilateral (0–25) y OpenCL; ms en pantalla; tecla `b` (CPU con IPP, sin IPP y OpenCL); 6,7× a 13,7× | Controles y ms: **EMULADOR**. Comparación con OpenCL: **TELÉFONO** (el emulador solo mide la CPU) | `resultados/etapa2/benchmark/`, gráficas de la Etapa 2, `resultados/etapa4/emulador/` | Benchmark de la app en un teléfono con OpenCL; el % de CPU en la pantalla de Android (el escritorio sí lo muestra) |
| **4. Integración espacial 3D con VTK (30 %; 15 % sin `cv::viz`)** | Textura dinámica en `cv::viz` (plano o cubo que gira), sin `imshow`. En el móvil, original, efecto y, si se elige, pasos intermedios | **VERIFICADO**: plano (`WImage3D`) y prisma que gira (`WMesh` con coordenadas de textura); ratón; pinhole verificado (T37: 1,8–2,5 px); FPS en pantalla real | Original \| Estelas y Etapas: **EMULADOR**, con capturas. **TELÉFONO** pendiente | `resultados/etapa3/captura_pantalla_*.png`, `vista3d_prisma_pantalla.mp4`, `resultados/etapa4/emulador/02_*, 03_*` | Capturas en el teléfono |

### 3.2 Informe y video-blog (5 puntos)

| Criterio (peso) | Qué pide | Estado | Material reutilizable |
|---|---|---|---|
| Descripción del trabajo (35 %) | Introducción, problema, propuesta, conclusiones y bibliografía | **NO IMPLEMENTADO** como informe. **DOCUMENTACIÓN**: el contenido técnico ya existe | README, `FUNDAMENTO_TECNICO.md`, documentos de las Etapas 2, 3 y 4 |
| Resultados y gráficas en tiempo real (25 %) | 1) FPS con GPU vs CPU; 2) memoria en los dos modos; 3) explicación matemática del filtro | En el escritorio, **VERIFICADO**: FPS por resolución, memoria por modo, perfil por etapa y FPS con VTK. En el móvil, **TELÉFONO** | `resultados/etapa2/grafica_*.png`, `resultados/etapa3/grafica_latencia_con_y_sin_vtk.png`, `FUNDAMENTO_TECNICO.md` |
| Redacción, citas a papers y esquema de la solución (20 %) | Citas académicas y un diagrama de la solución, como la figura 4 de la guía | Citas: **NO IMPLEMENTADO** (solo Tomasi y Manduchi, 1998). Esquema: **DOCUMENTACIÓN** (diagramas Mermaid en `ETAPA4_ANDROID.md`; falta uno consolidado de la Parte I) | Sección 8.3: referencias candidatas |
| Video en inglés con guion (20 %) | Explicar los aspectos principales | **NO IMPLEMENTADO** | Sección 8.2: guion propuesto |

### 3.3 Matriz por requisito del texto de la guía

| # | Requisito de la guía (Parte I) | Estado | Evidencia o comentario |
|---|---|---|---|
| 1 | Kernel propio que detecte bordes y efecto artístico tipo *Sketch* | **VERIFICADO** | DoG k×k: σ₂ = (k−1)/6, σ₁ = σ₂/1,6, suma cero; T21 |
| 2 | Dos pipelines: CPU con `cv::Mat` y T-API con `cv::UMat` + `setUseOpenCL(true)` | Escritorio **VERIFICADO**; móvil **EMULADOR** (ruta UMat sin dispositivo) y **TELÉFONO** | Plantilla `EcoBocetoT<M>`; T26–T31, T42 |
| 3 | App de escritorio en C++ con OpenCV | **VERIFICADO** | `vision.bin`, 44 de 44 pruebas |
| 4 | App móvil con Android Studio, JNI y C++ nativo | **EMULADOR**; **TELÉFONO** | `android/`, 9 de 9 pruebas instrumentadas |
| 5 | Demostrar en vivo el consumo de la GPU (GNU/Linux) | **VERIFICADO** con evidencia; **DOCUMENTACIÓN**: falta ensayar la demostración | `nvidia_smi_monitor.csv`, `grafica_uso_gpu_benchmark.png`, % de GPU en pantalla |
| 6 | Aumentar el kernel en tiempo real para saturar | Escritorio **VERIFICADO**; móvil **EMULADOR** | Kernel DoG 3–31; bilateral 0–25; mediana 1–15 |
| 7 | Controles de «tamaño y peso» de los kernels (ejemplo: ventana del bilateral) | Tamaños **VERIFICADO**. Peso: parcial | Hay control de ventanas, peso del eco α, límite de CLAHE, τ y color. **Posible observación:** σ₁ y σ₂ del DoG se derivan de k y la ganancia del trazo es fija (50). Si el docente entiende «peso» como los coeficientes del kernel, conviene exponer la razón σ₂/σ₁ o la ganancia (cambio pequeño) o justificarlo |
| 8 | Comparativa en pantalla de ms entre CPU y OpenCL | Escritorio **VERIFICADO** (tecla `b`); móvil **EMULADOR** (solo CPU) y **TELÉFONO** | Botón de benchmark de la app |
| 9 | 4 filtros distintos + el filtro diseñado | **VERIFICADO** | CLAHE (Ej. 5), mediana, bilateral, dilatación (Ej. 7) + DoG |
| 10 | Medir con `<chrono>` y mostrar ms, RAM y recursos en las dos plataformas | Escritorio **VERIFICADO** (ms, RAM, CPU %, GPU %, VRAM). Móvil **EMULADOR** (ms, JNI, extremo a extremo, RAM, estado térmico) | Android no muestra **% de CPU**: hueco pequeño |
| 11 | Filtro propio y parametrizado, distinto al de otros grupos | **VERIFICADO**; **DOCUMENTACIÓN** para sustentar la originalidad | Eco temporal de bocetos: no es el *Sketch* básico de la figura 2 |
| 12 | Escritorio: textura en `cv::viz` sobre una primitiva 3D | **VERIFICADO** | Plano y prisma que gira; capturas y video en la pantalla real |
| 13 | Diagrama de la solución, como la figura 4 | **DOCUMENTACIÓN** | Hay diagramas parciales; falta uno consolidado |
| 14 | Técnicas para atenuar el ruido de iluminación | **VERIFICADO** | CLAHE, mediana, bilateral, umbral `THRESH_TOZERO`, morfología, rampa de píxeles |
| 15 | Gráfica del efecto con manipulación de píxeles | **VERIFICADO** | D = min(255, 50·max(0, −E−τ)); papel = 255 − D; base × papel; suma ponderada del eco |
| 16 | Citar el código de terceros y el generado por LLMs | **DOCUMENTACIÓN** | Hay una nota en el README («Origen del contenido») y `CORRESPONDENCIA_CLASE.md`. Falta la declaración formal en el informe |
| 17 | Presentar funcionando en vivo | **DOCUMENTACIÓN** y **TELÉFONO** | Fecha sin confirmar; falta guion de demostración; el portátil no tiene cámara |
| 18 | Informe en una herramienta Web 2.0 y video-blog en inglés | **NO IMPLEMENTADO** | Plan en la sección 8 |
| 19 | En el móvil: original y efecto final, y pasos intermedios opcionales | **EMULADOR**; **TELÉFONO** | Vistas «Original \| Estelas» y «Etapas del boceto» |

## 4. Verificación de la Parte I (lista pedida)

| Componente | Estado | Evidencia | Comentario |
|---|---|---|---|
| Filtro artístico propio y 4 filtros parametrizables | **VERIFICADO** | `EcoBoceto.cpp`; T17–T25; `etapa1_filtros_sin_con.png`, `etapa1_kernel_dog_k11.png` | Escritorio, y el mismo núcleo en Android (T40) |
| Procesamiento en CPU y OpenCL | Escritorio **VERIFICADO**; Android **EMULADOR** solo en CPU y **TELÉFONO** para OpenCL | T26–T31, T42; `resultados/etapa4/emulador/logcat_estelas.txt` | El emulador demuestra el fallback, no la aceleración |
| Benchmarking reproducible | Escritorio **VERIFICADO** (dos corridas, 23 configuraciones × 3 pipelines, CSV y MD); Android **EMULADOR** | `resultados/etapa2/benchmark/` y `benchmark_repeticion/`; `resultados/etapa4/emulador/benchmark_*` | Las cifras del emulador corresponden a la CPU del portátil, no a un teléfono |
| Evidencia de ejecución en la GPU | Escritorio **VERIFICADO**; móvil **TELÉFONO** | `nvidia_smi_monitor.csv`, `kernels_opencl_compilados.txt`, `jit_primer_fotograma.txt`, `grafica_uso_gpu_benchmark.png` | Sin root, Android no da una medida de la GPU por proceso: hará falta el registro de la app y `dumpsys` |
| Renderizado 3D con VTK | **VERIFICADO** | `resultados/etapa3/` (capturas, 2 videos, T33–T39) | Con Optimus hay que lanzar con PRIME para dibujar en la NVIDIA (72 FPS en vez de 25) |
| App Android con C++ y JNI | **EMULADOR**; **TELÉFONO** | `android/`, `resultados/etapa4/` | APK de depuración de 90 MB (arm64 y x86_64) |
| Capturas, videos y tablas | Escritorio **VERIFICADO**; emulador **EMULADOR**; teléfono **NO IMPLEMENTADO**; video-blog **NO IMPLEMENTADO** | Sección 9 | Los videos actuales son de escenas sintéticas o de la vista 3D. Falta un video con una escena real |

## 5. Observaciones probables del profesor en la demostración en vivo

| Observación o pregunta probable | Respuesta y evidencia disponibles | Preparación pendiente |
|---|---|---|
| «Muéstrelo en el teléfono, con OpenCL» | Si el teléfono expone OpenCL, la app lo detecta y mide; si no, cae a la CPU y lo dice | **Conseguir y probar el teléfono antes de la demostración.** Revisar `public.libraries.txt` |
| «Suba el kernel hasta saturar y muestre la diferencia CPU/GPU» | Barritas k = 31 y d = 25; tecla `b`; carga máxima 13,7× | Ensayar la secuencia exacta y los comandos |
| «Muestre que se usa la GPU» | `nvidia-smi` en otra terminal y el % de GPU en pantalla | Lanzar con PRIME (`__NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia`). Sin PRIME, VTK dibuja en la Intel |
| «¿Por qué a ritmo de cámara OpenCL casi no gana?» | Con carga intermitente la GPU baja a P5/P8 y PCIe gen1 (Etapa 2, 4.6) | Saberlo explicar con la gráfica |
| «¿Por qué la CPU sin IPP es más rápida que con IPP?» | El bilateral de IPP usa un solo hilo hasta 1280×720 | Idem |
| «Deduzca el kernel: por qué DoG, por qué esas σ, por qué suma cero» | DoG ≈ LoG con razón 1,6 (Marr y Hildreth, 1980); suma cero, así que una zona plana da respuesta 0 | Poder escribirlo en la pizarra sin apuntes |
| «¿Qué hace `cv::ocl::finish()`? ¿Qué es la subida y la bajada?» | La T-API encola kernels de forma asíncrona; las transferencias por PCIe se miden aparte | Idem |
| «Explique la textura en VTK y el espacio afín» | `Affine3d` [R\|t], K pinhole, coordenadas de textura; T37 da un error de 1,8–2,5 px | Ensayar la explicación de las tres transformaciones |
| «¿Qué funciones no vio en clase?» | `CORRESPONDENCIA_CLASE.md` marca cada una como Ejemplo, Tutorial o Extensión | Estudiar las extensiones: `threshold`, `bilateralFilter`, `filter2D` con kernel propio, `multiply`/`convertTo`, `deque`, `ocl::finish`, `WMesh` con `tcoords`, `Affine3d`, JNI, Camera2 |
| «¿Qué escribió la IA y qué escribió usted?» | Nota en el README; historial de las sesiones | **Declaración formal** y dominio del código (sección 11) |
| «¿Cuánta memoria usa en cada modo?» | Escritorio: CPU 104 MB de RAM; OpenCL 272 MB de RAM + 146 MB de VRAM | Cifras del teléfono pendientes |
| «Ejecútelo con la cámara» | El escritorio también acepta un archivo de video | **Hoy no hay cámara en el portátil.** Conseguir una webcam USB o habilitar la integrada |
| «¿Por qué hay un modo siluetas?» | Es el trabajo del interciclo, conservado como opción | Una frase preparada |
| «¿La salida OpenCL es igual a la de la CPU?» | MAE ≤ 0,1, PSNR ≥ 50 dB (T26); diferencias de redondeo localizadas por etapa | Idem |

## 6. Parte II: reconocimiento de ASL con Shape Signatures

### 6.1 Qué pide la guía

1. **Entrenamiento offline en Python:**
   - **Dataset:** «26K ASL Sign Language Images Dataset (A-Z)» de Kaggle, solo con las 4 letras del grupo.
   - **Extracción:** segmentar la mano y tomar el contorno mayor, el centroide y la firma (distancia del centroide al perímetro).
   - **Descriptor:** FFT de la firma, quedándose con los **12 primeros armónicos sin la componente DC**.
   - **Modelo:** entrenar SVM, MLP o Random Forest y exportarlo.
2. **App Android con C++ y JNI:**
   - **Interfaz:** controles para mostrar u ocultar el original con los controles de umbral, la máscara binaria, el contorno con el centroide y la firma 1D desenrollada.
   - **Captura:** ventana de 3 s, promediando la FFT de los fotogramas en que la mano está estable.
   - **Envío:** un video y la cadena `[Firma_FFT_1, tiempo_1_ms]; ...`.
3. **Bot de Telegram en Python:**
   - **Clasificación:** decodifica el vector, predice la letra y responde con una imagen de referencia, más la letra y el tiempo en ms.
   - **Historial y alarma:** guarda los signos recibidos; si aparece la secuencia del grupo, dispara una alerta por correo o por Telegram.
4. **Otros requisitos:**
   - un diagrama de la arquitectura de red;
   - que la app de escritorio y el bot impriman RAM, FPS de inferencia y confianza;
   - citas del código de terceros;
   - demostración en vivo con videos de entornos reales ecuatorianos.
5. **Rúbrica del sistema (15 puntos):**
   - DSP e interfaz móvil, 20 %;
   - secuenciación y API, 20 %;
   - entrenamiento y clasificación, 20 %;
   - disparador, 20 % (10 % si la comunicación es por archivos o no se envía video);
   - un **segundo descriptor investigado e implementado desde cero**, con comparación estadística, 20 %.
6. **Rúbrica del informe (5 puntos):** pide además una **declaración de uso de IA con los prompts** y citas IEEE o APA.

### 6.2 Qué existe hoy

| Elemento | Estado |
|---|---|
| Código de la Parte II (segmentación de la mano, firma, FFT, ML, bot) | **NO IMPLEMENTADO**: no hay nada en el repositorio ni en las carpetas revisadas |
| Material del docente | En línea, **no local**: cuaderno `Fundamentos-Shape-Signature.ipynb` (Colab), Ejemplo 10 (contorno y firma), Ejemplo 11 y PDF de Hu, clases del 10, 12 y 17 de noviembre |
| Segmentación por color | Ejemplo 3 del docente (HSV con `inRange`), en `C++/CODIGO VLADIMIR/`; `~/Descargas/vision_hsv_cachyos.zip` (el mismo ejemplo, portado a CachyOS) |
| Entorno Python (`~/vision-computador/python/.venv`) | Instalados: OpenCV 5.0, numpy, scikit-learn 1.9.1, scipy, joblib, requests y matplotlib. **No instalados:** `python-telegram-bot`, PyTorch y `pyefd`, que no hacen falta si el descriptor se implementa desde cero |
| Dataset de Kaggle | No descargado. Hace falta una cuenta de Kaggle; tamaño y licencia por revisar |
| Grupo de proyecto, letras y secuencia | **Sin identificar.** «Grupo 2» es la sección del curso; el archivo se llama «G9». Si fuera el Grupo 9, las letras serían W, X, Y, Z; si fuera el 2, D, E, F, G. **No se debe suponer** |

### 6.3 Qué se puede reutilizar

| Componente actual | Uso en la Parte II |
|---|---|
| Proyecto Android completo: Gradle 9.6, AGP 9.5, NDK 30, módulo OpenCV, CMake con `opencv_java`, `local.properties` | Esqueleto de la app de la Parte II, sin repetir la configuración |
| Patrón de puente JNI: direcciones de `Mat`, `int[]` de parámetros, excepciones hacia Java, `synchronized` | Mismo patrón para las etapas de la mano |
| Capa nativa sin JNI que se prueba en el escritorio (`ProcesadorAndroid` y T40–T44) | Estructura para que la extracción de la firma en C++ se pruebe en el escritorio contra Python |
| Cámara Camera2 en un hilo de fondo, ciclo de vida, giro, registro CSV, métricas por segundo, pruebas instrumentadas | Directo |
| Vistas y mosaico (`pegar`, cuadrícula, vistas conmutables) | Los 4 cuadrantes de la figura 5: original, binaria, contorno y firma |
| `Rendimiento.cpp` (tiempos, `memoriaRAMMB`) | RAM y FPS que pide la guía |
| Infraestructura de pruebas (CTest, 44 pruebas) y documentación por etapas | Directo |
| Segmentación del modo siluetas (fondo, morfología, contornos) | Poco: la guía sugiere umbral de color (CIELAB o HSV), no resta de fondo. Sí sirven la limpieza morfológica y el contorno mayor |

### 6.4 Qué requiere desarrollo independiente

1. **Python offline:**
   - descargar y filtrar el dataset;
   - segmentar imágenes del dataset (fondos y luz distintos de la cámara en vivo);
   - contorno, centroide, firma remuestreada y FFT (12 armónicos sin DC, con normalización de escala);
   - entrenamiento, validación cruzada, matriz de confusión y exportación del modelo.
2. **C++ en Android:**
   - la misma firma y la misma FFT, con **paridad numérica** con Python;
   - umbral CIELAB o HSV con controles;
   - gráfica de la firma;
   - detección de estabilidad en la ventana de 3 s y promedio de vectores;
   - armado del *payload*;
   - grabación del video;
   - envío por red (permiso `INTERNET`, fuera del hilo principal).
3. **Servidor y bot en Python:**
   - recepción y decodificación;
   - predicción con confianza;
   - respuesta con imagen, letras y tiempos;
   - historial;
   - disparador de la secuencia;
   - alerta por correo (SMTP) o por Telegram;
   - impresión de RAM, FPS y confianza.
4. **Segundo descriptor desde cero:** por ejemplo, descriptores elípticos de Fourier (Kuhl y Giardina, 1982), con comparación estadística frente a la firma FFT.
5. **App de escritorio de la Parte II:** la guía pide que imprima RAM, FPS y confianza.
6. **Informe, diagrama de red, video en inglés, declaración de IA con prompts y videos de entornos reales.**

### 6.5 Riesgos de integración

| Riesgo | Por qué importa | Mitigación |
|---|---|---|
| Vectores distintos en Python y en C++ (orden del contorno, remuestreo, normalización, DC) | El modelo se entrena con un vector y recibe otro: la precisión cae sin que nada falle | Fijar una especificación única del vector y una prueba con la misma imagen en los dos lenguajes, con tolerancia |
| Las imágenes del dataset no se parecen a la cámara en vivo | Distinta segmentación, luz y fondo | Validar con capturas propias; umbrales calibrables; morfología (la guía lo advierte) |
| **Los bots de Telegram no ven mensajes de otros bots** (FAQ de bots de Telegram) | Si la app «habla» como bot con el bot del servidor, este no recibe nada | App → HTTP a un servidor Python que también es el bot y responde en el chat del usuario, o envío desde la cuenta del usuario. Probar con cURL antes, como pide la guía |
| Firewall de la universidad hacia `api.telegram.org` | La propia guía lo advierte | Probar en la red del laboratorio antes; tener un plan B (datos móviles) |
| Envío de video desde Android | La cámara de OpenCV y la grabación compiten; tamaño del video | Grabar los fotogramas procesados o un clip corto; confirmar con el docente si el video es obligatorio (20 % vs 10 %) |
| Hu como descriptor alternativo | Se vio en clase el 17 de noviembre y la rúbrica pide uno «no profundizado en clase» | Preguntar al docente; elegir EFD si no hay respuesta |
| Grupo, letras y secuencia sin confirmar | Entrenar con clases no asignadas está prohibido | Confirmarlo antes de descargar o entrenar |
| Secretos (token del bot, contraseña SMTP) | No deben quedar en git | Variables de entorno o un archivo ignorado |

### 6.6 Entregables de la Parte II según la rúbrica

1. **Sistema (15 puntos):**
   - app móvil con las 4 vistas y la firma con FFT;
   - ventana de 3 s y *payload* enviado por red;
   - modelo entrenado con el dataset y bot que responde con una imagen;
   - disparador de secuencia con alerta;
   - segundo descriptor implementado y comparado.
2. **Informe y video (5 puntos):**
   - introducción sobre inclusión;
   - matemática del paso del dominio espacial al frecuencial;
   - arquitectura distribuida;
   - documentación del segundo descriptor con análisis estadístico;
   - **declaración de IA con prompts**;
   - citas IEEE o APA;
   - esquema de la comunicación C++ ↔ Python;
   - video en inglés.
3. **Demostración en vivo** en la semana de revisión de finales, con videos de entornos reales.

## 7. Qué corresponde al 30 de noviembre

- **Corresponde, según la guía y el documento de contexto:** la **Parte I**.
  - El sistema en escritorio y en móvil, y su demostración en vivo en la semana de revisión del interciclo.
  - El informe (Web 2.0) y el video-blog en inglés.
- **No corresponde:** la Parte II, que va en la semana de revisión de exámenes finales.
- **Sin verificar:**
  1. si la demostración en vivo es antes o después del 30;
  2. qué archivos o enlaces exactos pide la actividad de AVAC;
  3. si el informe vale 4 o 5 puntos;
  4. qué herramienta Web 2.0 se acepta;
  5. la fecha de la Parte II.

## 8. Plan de documentación y presentación de la Parte I

### 8.1 Informe académico (herramienta Web 2.0)

**Herramienta.** Por decidir con el docente. Opciones: GitHub Pages (el repositorio ya existe, pero es **privado**: haría falta una página pública o dar acceso), Google Sites o Notion.

| Sección | Contenido | Se arma con |
|---|---|---|
| 1. Introducción y problema | Efecto artístico en tiempo real, cuello de botella de la CPU, multiplataforma | Guía; README |
| 2. Fundamentos y trabajos relacionados | DoG y LoG, bilateral, CLAHE, morfología, T-API y OpenCL, VTK | Referencias de 8.3 |
| 3. Propuesta: diseño del efecto | Fórmulas de 8.4; por qué primero el boceto y luego el eco; originalidad | `FUNDAMENTO_TECNICO.md` A.1–A.5 |
| 4. Arquitectura | **Un diagrama consolidado:** escritorio (CPU/OpenCL → VTK) y Android (Java → JNI → C++ → OpenCV/OpenCL) | Diagramas de `ETAPA4_ANDROID.md` y la figura 4 de la guía |
| 5. Implementación | Plantilla `EcoBocetoT<M>`, T-API y `finish()`; VTK (poses, pinhole, textura); JNI e hilos | `ETAPA2_OPENCL.md`, `ETAPA3_VTK.md`, `ETAPA4_ANDROID.md` |
| 6. Resultados | FPS CPU vs GPU por resolución; saturación del kernel; memoria por modo; uso de GPU; FPS con VTK; equivalencia CPU/GPU; Android (teléfono cuando exista; emulador rotulado) | `resultados/etapa2/grafica_*.png`, `resultados/etapa3/grafica_latencia_con_y_sin_vtk.png`, `T26_cpu_opencl_diferencia_x50.png` |
| 7. Discusión | IPP con un solo hilo; estados de energía; PCIe x4; Optimus; escritorio frente a móvil | Etapas 2–4 |
| 8. Conclusiones | — | Nuevo |
| 9. Referencias (IEEE) | 8.3 | Nuevo |
| 10. Declaración de uso de IA | Herramienta y modelo, qué se generó, cómo se verificó (44 + 9 pruebas, ASan, revisión) y los **prompts del estudiante** como anexo; el autor responde por cada línea | Historial de las sesiones (los mensajes de autorización de cada etapa) |
| Anexo | Tablas de pruebas; enlace al repositorio | `PRUEBAS.md` |

### 8.2 Video-blog en inglés (unos 7 minutos)

| Tiempo | Contenido | Material |
|---|---|---|
| 0:00–0:30 | Título, equipo y problema | Diapositiva |
| 0:30–1:45 | Diseño del efecto: DoG, trazo, papel y eco (fórmulas) | Figuras de la Etapa 1 |
| 1:45–3:15 | Escritorio en vivo: CPU vs OpenCL, saturar el kernel, ms en pantalla, `nvidia-smi` | Grabación nueva (OBS); necesita cámara o un video real |
| 3:15–4:15 | VTK: plano y prisma que gira, interacción | `vista3d_prisma_pantalla.mp4` o una grabación nueva |
| 4:15–5:30 | Android **en el teléfono**: vistas, controles, estado de OpenCL, métricas | `adb shell screenrecord` en el teléfono. **Sin teléfono no se graba este tramo como si fuera real**; si hace falta, se muestra el emulador rotulado como tal |
| 5:30–6:30 | Resultados: gráficas de FPS, memoria y saturación | Gráficas de la Etapa 2 |
| 6:30–7:00 | Conclusiones, limitaciones y uso de IA | — |

Reglas para el informe y el video:
- no se presentan capturas de teléfono ni resultados de OpenCL móvil que no existan;
- las cifras del emulador van rotuladas;
- los videos con el rostro del estudiante se publican solo con su decisión expresa (hoy esas capturas están fuera de git por privacidad).

### 8.3 Referencias candidatas (verificar cada cita antes de incluirla)

- C. Tomasi y R. Manduchi, «Bilateral filtering for gray and color images», *Proc. ICCV*, 1998, pp. 839–846.
- D. Marr y E. Hildreth, «Theory of edge detection», *Proc. R. Soc. Lond. B*, vol. 207, pp. 187–217, 1980.
- H. Winnemöller, J. E. Kyprianidis y S. C. Olsen, «XDoG: An eXtended difference-of-Gaussians compendium including advanced image stylization», *Computers & Graphics*, vol. 36, n.º 6, pp. 740–753, 2012.
- K. Zuiderveld, «Contrast limited adaptive histogram equalization», en *Graphics Gems IV*, Academic Press, 1994, pp. 474–485.
- T. S. Huang, G. J. Yang y G. Y. Tang, «A fast two-dimensional median filtering algorithm», *IEEE Trans. ASSP*, vol. 27, n.º 1, pp. 13–18, 1979.
- J. E. Stone, D. Gohara y G. Shi, «OpenCL: A parallel programming standard for heterogeneous computing systems», *Computing in Science & Engineering*, vol. 12, n.º 3, pp. 66–73, 2010.
- K. Pulli, A. Baksheev, K. Kornyakov y V. Eruhimov, «Real-time computer vision with OpenCV», *Communications of the ACM*, vol. 55, n.º 6, pp. 61–69, 2012.
- G. Bradski, «The OpenCV Library», *Dr. Dobb's Journal of Software Tools*, 2000.
- W. Schroeder, K. Martin y B. Lorensen, *The Visualization Toolkit*, 4.ª ed., Kitware, 2006.
- R. C. Gonzalez y R. E. Woods, *Digital Image Processing*, 4.ª ed., Pearson, 2018.
- R. Szeliski, *Computer Vision: Algorithms and Applications*, 2.ª ed., Springer, 2022.
- Para la Parte II, más adelante:
  - Zahn y Roskies (1972), descriptores de Fourier;
  - Kuhl y Giardina (1982), descriptores elípticos de Fourier;
  - Hu (1962), momentos invariantes;
  - Cortes y Vapnik (1995), SVM;
  - Breiman (2001), Random Forest;
  - Pedregosa et al. (2011), scikit-learn.

### 8.4 Fórmulas que debe tener el informe

| Qué | Fórmula |
|---|---|
| Eco temporal | $O(t) = \sum_{k=0}^{N-1} w_k\, S(t - k\Delta)$, con $w_0 = \alpha$, $w_k = \frac{1-\alpha}{N-1}$, $\sum w_k = 1$ |
| Kernel DoG | $h = \frac{G_{\sigma_1}}{\sum G_{\sigma_1}} - \frac{G_{\sigma_2}}{\sum G_{\sigma_2}}$, con $\sigma_2 = \frac{k-1}{6}$, $\sigma_1 = \frac{\sigma_2}{1{,}6}$ y $\sum h = 0$ |
| Respuesta | $E = h * I$, calculada con `filter2D` en coma flotante |
| Trazo | $D = \min\big(255,\; 50 \cdot \max(0, -E - \tau)\big)$ |
| Papel y boceto | papel $= 255 - \mathrm{dilate}(D)$; $S = B \odot \frac{\text{papel}}{255}$, con $B = c\,I + 255(1-c)$ |
| Bilateral | $w(p,q) = e^{-\lVert p-q\rVert^2/2\sigma_s^2}\, e^{-(I_p-I_q)^2/2\sigma_c^2}$, con $\sigma_s = d/3$ y $\sigma_c = 30$ |
| Speedup | $S = \frac{T_\text{CPU}}{T_\text{subida} + T_\text{núcleo} + T_\text{bajada}}$ |
| Equivalencia | $\text{PSNR} = 10 \log_{10} \frac{255^2}{\text{MSE}}$ |
| VTK | $f = \frac{H/2}{\tan 15^\circ}$, $\tilde{u} = K\,[R \mid t]\,\tilde{X}$, $s = \frac{u + 1/2}{W}$, $t = \frac{v + 1/2}{H}$ |

## 9. Inventario de evidencias

| Grupo | Archivos | Sirve para | Falta |
|---|---|---|---|
| Etapa 1: efecto | `resultados/etapa1_original_referencia_boceto_t100.png`, `etapa1_boceto_imagenes_reales.png`, `etapa1_filtros_sin_con.png`, `etapa1_kernel_dog_k11.png`, `etapa1_copias_alfa60.png`, `etapa1_demo_eco.mp4` | Informe (3) y video (0:30–1:45) | Un video del efecto con una escena real de cámara |
| Interciclo (siluetas) | `demo_comparacion.mp4`, `comparacion_*.png`, `alfa_por_edad.png`, `mascara_persona_t100.png` | Contexto del modo siluetas | — |
| Etapa 2: CPU vs OpenCL | `resultados/etapa2/benchmark/` y `benchmark_repeticion/` (md, csv, perfil), `entorno.txt`, `app_cpu_vs_opencl.txt`, `jit_primer_fotograma.txt`, `kernels_opencl_compilados.txt`, `nvidia_smi_monitor.csv`, 4 gráficas, `T26_cpu_opencl_diferencia_x50.png` | Informe (6) y video (5:30–6:30) | — |
| Etapa 3: VTK | `resultados/etapa3/app_pantalla.txt`, `captura_pantalla_plano_nvidia_prime.png`, `captura_pantalla_prisma_intel.png`, `grafica_latencia_con_y_sin_vtk.png`, imágenes de T33/T35/T37/T39, `vista3d_prisma_pantalla.mp4`, `vista3d_prisma_demo_fuera_de_pantalla.mp4` | Informe (5–6) y video (3:15–4:15) | — |
| Etapa 4: Android | `resultados/etapa4/emulador/` (10 capturas, benchmark, `registro_*.csv` y su gráfica, XML de 9 pruebas, logcat, `dispositivo.txt`), `apk_contenido.txt`, `gradle_pruebas_instrumentadas.txt` | Informe (5–6), siempre rotulado como emulador | **Todo lo del teléfono:** capturas, video, benchmark con OpenCL, registro térmico, `dumpsys meminfo` |
| Pruebas | `resultados/compilacion.txt`, `ctest.txt`, `salida_pruebas.txt`, `reporte_pruebas.md`; `docs/PRUEBAS.md` | Anexo del informe y sustentación | — |
| Documentos | README, `FUNDAMENTO_TECNICO.md`, `CORRESPONDENCIA_CLASE.md`, `ETAPA2_OPENCL.md`, `ETAPA3_VTK.md`, `ETAPA4_ANDROID.md`, `graficas_etapa2/3/4.py` | Fuente del informe | Informe Web 2.0, referencias, declaración de IA, diagrama consolidado, video en inglés |

## 10. Pendientes técnicos

**P0: antes de la demostración y del 30 de noviembre**
1. Confirmar con el docente:
   - la fecha de la demostración en vivo;
   - qué se sube a AVAC;
   - la herramienta Web 2.0;
   - si el informe vale 4 o 5 puntos.
2. Validar con un teléfono físico (sección 10.5 de `ETAPA4_ANDROID.md`):
   - OpenCL;
   - las 9 pruebas en arm64;
   - capturas;
   - benchmark;
   - 10 minutos con CPU y 10 con OpenCL, para ver el estrangulamiento térmico.
3. Conseguir una cámara para el escritorio (webcam USB o la integrada habilitada) y probar `vision.bin` con ella.
4. Guion de demostración con los comandos exactos (PRIME, `nvidia-smi`, saturación, tecla `b`, app Android).

**P1: mejoras pequeñas de la Parte I** (cada una de minutos a horas, con pruebas)
1. ~~% de CPU del proceso en la pantalla de Android, como en el escritorio.~~ **Hecho en la Etapa 5:** % de un núcleo y del total, y columnas en el registro.
2. ~~«Peso» del kernel.~~ **Hecho en la Etapa 5:** h' = g·h, con barrita y deslizador; con g = 1 da el comportamiento original (T45).
3. ~~APK solo arm64 para el teléfono.~~ **Hecho en la Etapa 5:** `app-arm64-v8a-debug.apk` de 27,7 MB; se conservan el de x86_64 y el universal.

**P2: después del 30 de noviembre**
- La Parte II completa (sección 12).

## 11. Riesgos para la sustentación

| Riesgo | Impacto | Mitigación |
|---|---|---|
| **Factor individual (0,0 a 1,0) aplicado a los 15 puntos:** el código se escribió con asistencia de IA y la guía penaliza no poder explicarlo o usar funciones no vistas sin entenderlas | Muy alto: multiplica toda la nota práctica | Guía de estudio por módulo (efecto, T-API, VTK, JNI), con cada fórmula y cada función de la lista de Extensiones; ensayo de preguntas sin apuntes; declaración de IA honesta |
| Sin teléfono, o un teléfono sin OpenCL expuesto | Partes móviles de los criterios 1, 3 y 4 | Conseguir un teléfono (mejor si tiene GPU Adreno o Mali con OpenCL) y probarlo antes de la demostración |
| Sin cámara en el portátil | La demostración del escritorio en tiempo real no arranca con la cámara | Webcam USB; el video de archivo queda como respaldo |
| Fecha de la demostración desconocida | Podría llegar antes de terminar el informe o el teléfono | Confirmarla este fin de semana; ordenar el plan según la fecha |
| Optimus: VTK en la Intel por defecto | FPS bajos y GPU NVIDIA ociosa durante la demostración | Lanzar siempre con PRIME (comando en el README) |
| Demostración en un PC del laboratorio | OpenCV 4.14 con OpenCL y VTK no estaría instalado | Usar el portátil propio |
| Entrega tardía en AVAC | Precedente: el Boletín 2 llegó 22 minutos tarde | Subir el 28 o 29 de noviembre, no el 30 por la noche |
| Confundir el emulador con el teléfono | Afirmaciones falsas en el informe o el video | Los documentos ya separan las dos cosas; mantener los rótulos |
| Originalidad frente a otros grupos | «No se aceptan dos grupos con el mismo pipeline» | El eco temporal de bocetos es propio; explicarlo con las fórmulas |

## 12. Plan de trabajo priorizado

**Parte I, hasta el lunes 30 de noviembre:**

| Cuándo | Qué | Depende de |
|---|---|---|
| Sáb. 21 – dom. 22 | Preguntar al docente lo de P0.1; conseguir el teléfono y la cámara; revisar esta auditoría | El estudiante |
| Dom. 22 – lun. 23 | Sesión con el teléfono (unas 2 h); corregir lo que aparezca; P1.1–P1.3 si se aprueban; completar las tablas «pendiente» de `ETAPA4_ANDROID.md` | Teléfono conectado |
| Lun. 23 – mar. 24 | Informe Web 2.0 a partir de los documentos (8.1), con las referencias verificadas, la declaración de IA y el diagrama consolidado | Herramienta elegida |
| Mié. 25 – jue. 26 | Guion y grabación del video en inglés (8.2); edición | Teléfono y cámara |
| Jue. 26 – vie. 27 | Preparación de la defensa: guía de estudio y ensayo de la demostración completa | — |
| Sáb. 28 | Revisión final y **entrega en AVAC** | — |
| Dom. 29 – lun. 30 | Margen | — |

Si la demostración en vivo resulta ser la semana del 23, se adelantan el teléfono, la cámara, el guion de demostración y el estudio, y el informe y el video pasan después.

**Parte II, después de la Parte I y con el grupo confirmado:**
1. **Paso 0:** confirmar el grupo, las letras, la secuencia, el descriptor alternativo aceptado y si el envío de video es obligatorio.
2. **Paso 1:** Python offline (dataset, firma, FFT, modelo y métricas). Es independiente del teléfono y elimina pronto el riesgo matemático.
3. **Paso 2:** el bot y el servidor, probados con cURL como recomienda la guía.
4. **Paso 3:** la app de Android reutilizando la Etapa 4, con paridad numérica contra Python.
5. **Paso 4:** el segundo descriptor y la comparación estadística.
6. **Paso 5:** integración con videos reales, informe y video.

## 13. Recomendación

**La siguiente etapa debería ser el cierre de la Parte I:**
1. la validación con el teléfono;
2. las mejoras P1 pequeñas;
3. el informe Web 2.0;
4. el video-blog en inglés;
5. la preparación de la defensa.

**La Parte II debería esperar** hasta después de la entrega del 30 de noviembre. Razones:

1. **Plazo:** lo que vence es la Parte I. La Parte II es para la semana de exámenes finales.
2. **Puntaje en juego:** el informe y el video de la Parte I (5 puntos) están sin hacer. La parte móvil toca los criterios 1, 3 y 4 de la rúbrica (75 % del proyecto) y hoy solo está verificada en el emulador.
3. **Factor individual:** multiplica los 15 puntos de cada parte. Preparar la defensa de lo que ya existe rinde más que escribir código nuevo que también habría que defender.
4. **Dependencias de la Parte II sin resolver:** grupo, letras, secuencia, descriptor aceptado y video. Empezar ahora arriesga entrenar con clases equivocadas.
5. **Orden dentro de la Parte II:** cuando empiece, conviene hacerlo por el pipeline offline en Python. No necesita teléfono, fija la especificación del vector y valida la matemática antes de llevarla a C++ y Android.

Esta auditoría queda sin commit, para tu revisión. No se empezó la Parte II ni el informe final.
