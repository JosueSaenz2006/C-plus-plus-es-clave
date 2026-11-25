# Guion del video-blog: traducción al español para estudiar

> Versión para grabar en inglés: [VIDEO_GUION_EN.md](VIDEO_GUION_EN.md) · Índice: [README.md](../README.md)

Cada segmento tiene la misma numeración que el guion en inglés. Debajo de cada traducción hay una nota **«Para entenderlo»** que dice qué hay que saber explicar con palabras propias si el profesor pregunta.

---

## 1. Apertura y problema

¡Hola! Este es nuestro proyecto integrador de Visión por Computador en la Universidad Politécnica Salesiana. Nuestro objetivo fue crear un efecto de video propio en tiempo real: cada fotograma se convierte en un boceto a lápiz, y los bocetos de los últimos fotogramas quedan detrás del sujeto en movimiento como copias que se desvanecen: una «estela de bocetos».

El proyecto tuvo tres retos de ingeniería. Primero, el efecto es costoso: varios filtros no lineales y una convolución grande en cada fotograma. Segundo, el mismo algoritmo tenía que correr en un escritorio y en un teléfono Android. Tercero, teníamos que demostrar con mediciones honestas cuándo ayuda de verdad la GPU.

**Para entenderlo:** el «tiempo real» a 30 FPS deja 33 ms por fotograma. Con la CPU, el bilateral grande y el kernel de 31×31 no caben en ese tiempo a 720p.

## 2. El efecto, paso a paso

Les muestro el pipeline. Convertimos el fotograma a gris y luego aplicamos cuatro filtros que estudiamos en clase.

CLAHE iguala el contraste localmente, para que los trazos no dependan de la iluminación. La mediana elimina el ruido impulsivo. El bilateral suaviza las texturas pero conserva los bordes fuertes, porque pondera a los vecinos por distancia y también por la similitud de su intensidad. Después de nuestro kernel de bordes, una dilatación morfológica engrosa la línea del lápiz.

Cada filtro tiene una barrita, y llevarla al mínimo lo desactiva, así podemos mostrar qué aporta cada uno.

**Para entenderlo:**
- CLAHE trabaja por bloques de 8×8 y recorta el histograma para no amplificar el ruido.
- La mediana toma el valor central de la ventana: un punto aislado no la cambia.
- El bilateral usa dos gaussianas, una espacial y otra de intensidad (σ_c = 30).
- La dilatación toma el máximo en la vecindad, y el trazo es lo «brillante» antes de invertir el papel.

## 3. La matemática de nuestro kernel y de la estela

Nuestro filtro propio es una diferencia de gaussianas: una gaussiana estrecha menos una ancha, cada una normalizada para sumar uno. La sigma ancha es k menos uno sobre seis, así tres sigmas llenan la ventana de k por k, y la sigma estrecha es la ancha dividida entre 1,6. Con esa razón, la diferencia de gaussianas aproxima el laplaciano de la gaussiana, como mostraron Marr y Hildreth.

Importan dos propiedades. El kernel suma cero, así que una zona plana da respuesta exactamente cero y no hay trazo. Y en el lado oscuro de un borde la respuesta es negativa: ahí dibujamos.

La oscuridad del trazo es D igual al mínimo entre 255 y cincuenta veces el máximo entre cero y menos E menos tau, donde tau es un umbral. También agregamos un peso del kernel, g. Como la convolución es lineal, escalar el kernel por g escala la respuesta por g, así que el umbral efectivo pasa a ser tau sobre g. Con g igual a uno obtenemos exactamente nuestro boceto original, y nuestra prueba T45 lo comprueba bit a bit.

Por último, la estela es una suma ponderada de N bocetos separados delta fotogramas. Los pesos suman uno, así que el fondo nunca se oscurece.

**Para entenderlo:**
- El DoG es un pasa banda: quita el nivel medio y el ruido fino.
- La suma cero es lo que hace que «lo plano dé cero», igual que una derivada.
- **Linealidad:** filter2D(g·h) = g·filter2D(h).
- **Pesos del eco:** w₀ = α y los demás (1 − α)/(N − 1).
- **Búfer:** (N − 1)·Δ + 1 fotogramas, como máximo 81.

## 4. CPU frente a OpenCL

Escribimos el efecto una sola vez, como una plantilla de C++. Compilada con `cv::Mat`, corre en la CPU. Compilada con `cv::UMat`, la API transparente de OpenCV ejecuta cada función como un kernel de OpenCL en la GPU.

Hay un detalle que suele pasarse por alto: las llamadas de OpenCL son asíncronas. Una función con `UMat` solo encola el trabajo y vuelve. Por eso, antes de leer el reloj llamamos a `cv::ocl::finish`, y medimos por separado la subida, el kernel y la bajada.

En una GPU RTX 3060 de portátil, a 640 por 480, la CPU necesita unos 9,6 milisegundos por fotograma y OpenCL 1,43, con transferencias incluidas. Es 6,7 veces más rápido. A 1280 por 720 es 8,6 veces más rápido. Cuando subo el kernel a 31 y el bilateral a 25, la CPU baja a 26 milisegundos, mientras OpenCL se queda por debajo de 2 milisegundos: 14 veces más rápido.

Comparamos contra la configuración de CPU más rápida, porque aquí IPP de Intel ejecuta el bilateral en un solo hilo y haría ver a la CPU más lenta de lo que es.

Para mostrar que la GPU realmente trabaja, nvidia-smi informa cerca de 53 % de uso de la GPU y 146 megabytes de memoria de la GPU para nuestro proceso en modo OpenCL, y nada en modo CPU.

**Para entenderlo:**
- **Speedup total:** T_CPU / (subida + núcleo + bajada).
- **Las transferencias no se aceleran:** son el 31–36 % del total. Por Amdahl hay un techo de ~24× a 720p.
- **El primer fotograma OpenCL tarda más:** se compilan los kernels.

## 5. Vista 3D con VTK

En el escritorio, el resultado no se muestra en una ventana plana. Con el módulo `viz` de OpenCV, que está construido sobre VTK, cada fotograma procesado se convierte en la textura de un plano o de un prisma que gira.

Cada cara tiene su propia rotación y traslación. La cámara sigue el modelo pinhole: la distancia focal es la mitad de la altura de la imagen sobre la tangente de quince grados, y un píxel u de la textura corresponde a la coordenada u más un medio, sobre el ancho.

Verificamos esta geometría: proyectamos las esquinas con nuestra propia matriz de cámara y las comparamos con el render real. El error fue menor a dos píxeles y medio.

Un hallazgo práctico: en este portátil la ventana de VTK la dibuja por defecto la GPU de Intel, y la NVIDIA baja a un estado de bajo consumo. Con PRIME, la NVIDIA procesa y dibuja, y pasamos de 25 a 72 fotogramas reales por segundo.

**Para entenderlo:**
- **Proyección:** s·[u, v, 1]ᵀ = K·[R | t]·[X, Y, Z, 1]ᵀ.
- **Una cara plana** se proyecta con una homografía 3×3.
- **El ángulo de visión** vertical de VTK es de 30°, de ahí la tangente de 15°.
- **PRIME** se activa con dos variables de entorno solo para ese proceso.

## 6. Aplicación Android

También construimos una app Android nativa: Eco Boceto. Abre directamente en el efecto: un selector compara el original con las estelas, una barra fija cuántas estelas aparecen y un botón cambia entre la cámara trasera y la frontal. Un distintivo rojo, «EN DIRECTO», aparece solo mientras se procesan fotogramas.

Cada fotograma va por JNI al mismo código C++ del escritorio; no reescribimos el algoritmo en Java. Un panel avanzado guarda todas las opciones técnicas.

En el Galaxy A56, el APK estable corrió en CPU y mostró unos 30 FPS. Su OpenCV se había compilado sin OpenCL. Recompilamos OpenCV con soporte y verificamos los 256 resultados de un kernel en la Xclipse 540. Los clips son del emulador y de una secuencia sintética.

**Para entenderlo:**
- «Unos 30 fotogramas por segundo» es la mediana de FPS en pantalla (29,7) del registro de 13,4 min de la 1.2, y «21 milisegundos», la del procesamiento nativo (21,0 ms). Con la 1.3 y la cámara trasera: 29,4 FPS y 20,1 ms.
- La frontal da 23,8 FPS; la causa no está medida.
- El experimento posterior comparó las rutas con los mismos fotogramas sintéticos. Los FPS de procesamiento se midieron aparte de los de presentación en vivo.
- La CPU es la opción inicial. El selector manual OpenCL se habilita cuando hay un dispositivo. La mediana 7 sigue en CPU.
- Si se graba la pantalla del teléfono (opcional y sin rostros), hay que cambiar la última frase.

## 7. Resultados, limitaciones y conclusiones

En resumen: nuestro efecto combina un kernel DoG propio con cuatro filtros clásicos y una estela temporal. Gracias a la API transparente, una sola implementación corre en la CPU y en la GPU con salida equivalente. Y OpenCL fue entre 6,7 y 14 veces más rápido que la mejor CPU.

También aprendimos que los speedups dependen de las condiciones. Las transferencias, los estados de energía de la GPU y la elección de la CPU de referencia pueden cambiar el resultado de 1 a 14 veces.

La versión estable pasó 45 pruebas de escritorio y 31 en el emulador Android. La variante experimental tuvo 13 pruebas físicas iniciales. Comparamos ocho casos. OpenCL aceleró el bilateral de alta carga hasta 2,36× a 720p. La CPU fue más rápida en seis casos y se mantiene como opción predeterminada.

Por último, usamos un asistente de programación con IA, Claude Code, durante el desarrollo. Lo declaramos en nuestro informe, verificamos todo con pruebas y somos responsables de explicar cada línea. ¡Gracias por vernos!

**Para entenderlo:** la última frase compromete al estudiante. Antes de grabarla, repasar el banco de preguntas (`BANCO_PREGUNTAS_SUSTENTACION.md`).
