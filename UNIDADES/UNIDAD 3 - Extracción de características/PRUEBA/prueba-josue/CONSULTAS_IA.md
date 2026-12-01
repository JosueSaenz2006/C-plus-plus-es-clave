# Registro de uso de inteligencia artificial

## Asistencia inicial

**Herramienta:** CLaude Code. `CONTEXTO_RESOLUCION.md` indica Claude Sonnet 5.5 MAX.

**Qué hizo:**
- Diagnóstico exploratorio del PNG: `diagnostico_temporal.py` y `comparacion_ordenes.png`, ambos en Python.
- Primera versión del programa, guardada sin cambios en `version_preliminar1.cpp`.
- Evidencias iniciales: `canal_*.png`, `rotacion_4/5.png`, `hipotesis_orden_012.png`, `rojo_corregido.png` y `verde_expandido.png`.
- La nota `CONTEXTO_RESOLUCION.md`.

**Prompts:** A continuacion se presenta todo lo realizado con claude code

## Revisión con Claude Code

**Modelo:** Claude Opus 5.5 (`claude-opus-5-5`), en Claude Code (extensión de VS Code), el 1 de diciembre de 2026.

**Tareas:**
1. Leer las skills `vision-ups-u1-u2` y Ponytail, el enunciado, el LEEME y los ejemplos del docente. Se citan Ej-2, Ej-3, Ej-4, Ej-5 y Ej-9.
2. Repetir el diagnóstico por su cuenta con Python, fuera de la solución. Resultados:
   - canal 0: 12471 impulsos (4,06 %);
   - canal 1: rotación k = 5;
   - canal 2: rango [92, 161];
   - orden: BGR = (1,2,0).
3. Reescribir `Principal.cpp` al estilo del docente.
4. Compilar con OpenCV 5.0.0 (`make`) y ejecutar. La salida está en `resultados.txt`.
5. Generar las evidencias en C++: `histograma_0/1/2.png`, `rotaciones.png`, `ordenes.png` y `restaurada.png`.
6. Hacer las tres consultas de abajo y redactar `BITACORA_HIPOTESIS.md`, `EXPLICACION_MATEMATICA.md` y `DEFENSA_ESCRITA.md`.



## Consultas al revisor secundario

Las tres consultas se hicieron después de tener una versión funcional del programa.
- **Modelo:** se pidió con el alias `sonnet` del Agent tool de Claude Code. Los tres agentes respondieron "Claude Sonnet 5.5"; el primero dio además el ID `claude-sonnet-5-5`.
- **Momento:** las tres se lanzaron en paralelo el **2026-12-01 a las 16:34:52 (UTC−5)**. Las tres respuestas llegaron antes de las 16:37:31.
- **Contexto añadido:** en cada prompt agregué al final las rutas, la instrucción de solo lectura y el pedido de que el modelo dijera qué modelo era.

## Consulta 1

**Datos:**
- **Modelo:** Claude Sonnet 5.5 (`claude-sonnet-5-5`).
- **Fecha y hora:** 2026-12-01 16:34:52 −05; duró 17,9 s.
- **Fragmento consultado:** `Principal.cpp`, líneas 5–14 (las librerías).

**Prompt textual enviado:**
````text
Oye mi claudsito xd, revisando mi Principal.cpp no estoy muy seguro de si estas librerías están bien o si estoy utilizando algunas de más. Mi profe normalmente hace todo dentro del main y trabaja con Mat, Vec3b y uchar. ¿Puedes comparar las librerías que estoy usando con sus ejemplos de la unidad 1 y 2 y explicarme cuáles realmente necesito y para qué sirve cada una? No quiero meter cosas que todavía no hemos visto ya que estudie usando chatgpt xd.

Este es el bloque de librerías de mi Principal.cpp:

```cpp
#include <iostream> // Entrada y salida por consola (cout)
#include <cmath> // Operaciones matemáticas (round, abs)

#include <opencv2/core/core.hpp> // Mat, Vec3b, uchar
#include <opencv2/highgui/highgui.hpp> // imshow, waitKey
#include <opencv2/imgproc/imgproc.hpp> // medianBlur, line, putText
#include <opencv2/imgcodecs/imgcodecs.hpp> // imread, imwrite

using namespace std;
using namespace cv;
```

Contexto: mi programa completo está en "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 3 - Extracción de características/PRUEBA/prueba-josue/Principal.cpp" y los ejemplos de mi profe están en "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 1 - Formación y adquisición de imágenes/EJEMPLOS DE CODIGO-VLADi-unidad1" y "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 2 - Operaciones y preprocesamiento de imágenes/ejemploCODIGOVladiUNIDAD2" (cada Ejemplo-N tiene su Principal.cpp). Puedes leerlos, pero no modifiques ni crees ningún archivo. Respóndeme corto y en español. Empieza tu respuesta diciendo qué modelo eres.
````

**Respuesta real recibida:**
````text
Soy Claude Sonnet 5.5 (claude-sonnet-5-5).

Tus 6 librerías están bien y no sobra ninguna. Todas aparecen en los Principal.cpp de tu profe de U1 y U2, y todas las usas de verdad. No leí cada ejemplo completo. Conté los #include de los 9 Principal.cpp con grep y busqué las funciones en tu archivo.

- `<iostream>`: la usas para `cout`. Tu profe la incluye siempre.
- `<cmath>`: la usas para `round` (línea 92) y `abs` (línea 66). Tu profe la incluye siempre. Si quisieras recortar algo, esta sería la única candidata: con enteros, `abs` viene de `<cstdlib>` y no de `<cmath>`. Pero `round` sí necesita `<cmath>`, así que se queda.
- `opencv2/core/core.hpp`: da `Mat`, `Vec3b`, `uchar`, `Point` y `Scalar`. Es la base.
- `opencv2/highgui/highgui.hpp`: da `imshow` y `waitKey`. Los usas.
- `opencv2/imgproc/imgproc.hpp`: da `medianBlur` (línea 81), `line` (línea 51) y `putText` (líneas 75 y 106). Los tres están en esta librería.
- `opencv2/imgcodecs/imgcodecs.hpp`: da `imread` (línea 17) e `imwrite` (líneas 52, 123, 124 y 125).

Tu profe también incluye `<vector>`, `<sstream>`, `<random>`, `<fstream>`, `<filesystem>`, `<cstring>`, `<cstdlib>`, `<opencv2/video/video.hpp>` y `<opencv2/videoio/videoio.hpp>`. Tú no las incluyes y no te hacen falta. Esto es solo una comparación de includes, no probé a compilar.

Ojo con una cosa. `to_string` (usado en las líneas 52, 75 y 106) viene de `<string>`. Ahora mismo compila porque `<iostream>` ya lo trae. Tu profe tampoco incluye `<string>` aparte, así que está igual que él.

No revisé que tu lógica funcione, solo los includes.
````

**Recomendaciones aceptadas:**
- Mantener las 6 librerías y no añadir `video`, `videoio`, `<vector>`, `<random>` ni las demás del docente que este programa no usa.

**Recomendaciones descartadas:**
- Añadir `<string>`. El programa compila, el docente tampoco lo incluye y el núcleo de OpenCV ya trae `std::string`.
- Una afirmación inexacta: desde C++17, `<cmath>` también declara `abs` para enteros. No cambia nada, porque `<cmath>` se queda por `round`.

**Cambios realizados:** ninguno.

**Verificación posterior:** con `grep -n` comprobé que las líneas citadas (17, 51, 52, 66, 75, 81, 92, 106 y 123–125) son correctas. El programa compila sin advertencias con `make`.

## Consulta 2

**Datos:**
- **Modelo:** Claude Sonnet 5.5.
- **Fecha y hora:** 2026-12-01 16:34:52 −05; duró 22,1 s. Respondió sin abrir archivos.
- **Fragmento consultado:** `Principal.cpp`, líneas 57–78 (prueba de las 8 rotaciones) y línea 91 (rotación inversa al restaurar).

**Prompt textual enviado:**
````text
Mi profe lo pidió así, que la rotación de bits sea recorriendo los píxeles manualmente. No estoy seguro mi claudsito xd si estoy haciendo bien esta parte lolazo. ¿Hay alguna forma de simplificar mi recorrido con los for y el at sin utilizar métodos avanzados? Sobre todo quiero entender por qué se necesitan los desplazamientos y el 255 al final, porque capaz me pregunta eso en la defensa ya la verdad ando reciclando el codigo ofrecido por mi docente.

Este es mi recorrido de prueba de las rotaciones (líneas 57-78 de mi Principal.cpp):

```cpp
    // 2) Canal 1: probar las 8 rotaciones inversas (k bits a la derecha) recorriendo píxeles;
    //    la correcta es la imagen más continua: menor diferencia media entre vecinos horizontales
    for(int k=0;k<8;k++){
        suma = 0;
        for(int i=0;i<imagen.rows;i++){
            for(int j=0;j<imagen.cols;j++){
                valor = imagen.at<Vec3b>(i,j)[1];
                rotada.at<uchar>(i,j) = ((valor >> k) | (valor << (8-k))) & 255;
                if(j>0)
                    suma += abs(rotada.at<uchar>(i,j) - rotada.at<uchar>(i,j-1));
            }
        }
        suma = suma/(imagen.rows*(imagen.cols-1));
        cout << "Rotacion inversa k = " << k << ": diferencia media entre vecinos = " << suma << endl;
        if(menor<0 || suma<menor){
            menor = suma;
            mejorK = k;
        }
        putText(rotada, "k = " + to_string(k), Point(10,40), FONT_HERSHEY_SIMPLEX, 1.2, Scalar(255), 3);
        rotada.copyTo(lienzoRotaciones(Rect((k%4)*imagen.cols, (k/4)*imagen.rows, imagen.cols, imagen.rows)));
    }
    cout << "  => canal 1: se deshace rotando " << mejorK << " bits a la derecha" << endl;
```

Y esta es la línea donde aplico la rotación inversa al restaurar (dentro del recorrido final, con pixel = imagen.at<Vec3b>(i,j)):

```cpp
            azul = ((pixel[1] >> mejorK) | (pixel[1] << (8-mejorK))) & 255;     // canal 1: rotación inversa
```

Al ejecutarlo me sale la menor diferencia con k = 5 (9.05) y la siguiente es k = 4 (28.94).

Contexto: mi programa completo está en "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 3 - Extracción de características/PRUEBA/prueba-josue/Principal.cpp" y los ejemplos de mi profe están en "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 1 - Formación y adquisición de imágenes/EJEMPLOS DE CODIGO-VLADi-unidad1" y "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 2 - Operaciones y preprocesamiento de imágenes/ejemploCODIGOVladiUNIDAD2" (cada Ejemplo-N tiene su Principal.cpp). Puedes leerlos, pero no modifiques ni crees ningún archivo. Respóndeme corto y en español. Empieza tu respuesta diciendo qué modelo eres.
````

**Respuesta real recibida:**
````text
Soy Claude Sonnet 5.5. No abrí tus archivos, porque con el código que pegaste alcanza para responder.

**¿Está bien?** Sí. El recorrido es el estándar del profe, con `for i`, `for j` y `at`. Que k=5 (9.05) le gane por tanto a k=4 (28.94) indica que es la rotación correcta, porque la imagen se ve continua.

**Simplificaciones:** no hay mucho que quitar. Lo único opcional es cambiar `valor` por `pixel[1]` para ahorrar una variable. Yo no lo tocaría, porque se lee bien.

**Por qué los desplazamientos.** Rotar no es lo mismo que desplazar. Con `>>` los k bits de la derecha se pierden, y con `<<` los bits de la izquierda quedan fuera del byte. La rotación consiste en que los bits que salen por un lado vuelvan a entrar por el otro.

Ejemplo con 8 bits, `valor = 10110011` y k = 3:
- `valor >> 3` da `00010110`. Bajó todo y se perdieron los 3 bits de la derecha (`011`).
- `valor << (8-3)`, es decir `<< 5`, deja esos 3 bits (`011`) arriba, en las posiciones 7, 6 y 5. El resultado es `...01100000`.
- El `|` los junta: `01110110`. Eso es la rotación a la derecha.

**Por qué el `& 255`.** `valor` es un `uchar` de 8 bits, pero C++ lo promueve a `int` de 32 bits antes de operar. Entonces `valor << (8-k)` produce bits extra en las posiciones 8 en adelante, que no existen en un byte. `255` es `11111111`, así que el `&` deja solo los 8 bits bajos y borra esa basura. Al guardar en un `uchar` el recorte pasaría solo, pero en la línea de `azul`, si es `int`, haría falta de verdad. Además deja explícito que el resultado cabe en 8 bits.

**Por qué k=0 funciona:** `valor << 8` queda totalmente fuera del byte, así que el `& 255` lo borra y solo queda `valor >> 0`, que es el mismo valor.

**Qué decir en la defensa:** "Rotar es desplazar a un lado y poner por el otro lado los bits que se salieron. El `& 255` recorta a 8 bits lo que sobra del desplazamiento a la izquierda."

No ejecuté nada ni comprobé el resto de tu programa.
````

**Recomendaciones aceptadas:**
- Usar su explicación de los desplazamientos, del `& 255` y del caso k = 0 para la defensa.
- Comprobé a mano su ejemplo: 10110011 rotado 3 a la derecha da 01110110. Es correcto.

**Recomendaciones descartadas:**
- Cambiar `valor` por `pixel[1]`. El propio revisor no lo recomienda y no simplifica nada real.
- Un matiz inexacto: el `& 255` tampoco es estrictamente obligatorio en la línea de `azul`, porque ese valor termina guardado en un `Vec3b` de 8 bits. Se conserva porque deja explícito el recorte a 8 bits.

**Cambios realizados:** ninguno.

**Verificación posterior:** la salida real del programa (`resultados.txt`) da D(5) = 9,05 y D(4) = 28,94. En `rotaciones.png` solo el panel k = 5 se ve limpio.

## Consulta 3

**Datos:**
- **Modelo:** Claude Sonnet 5.5.
- **Fecha y hora:** 2026-12-01 16:34:52 −05; duró 21,0 s.
- **Fragmentos consultados:** `Principal.cpp`, línea 38 (copia del canal 0), líneas 80–81 (mediana), 83–96 (inversión y reconstrucción) y 98–108 (lienzo de órdenes).

**Prompt textual enviado:**
````text
Una duda, si ya encontré cuál de los canales tiene ruido sal y pimienta, ¿está bien aplicar la mediana solamente a ese canal? Estaba pensando que si filtro toda la imagen podría perder información de los otros canales. ¿Cómo puedo hacer esta parte más sencilla y comprobar que el orden BGR quedó bien? Básate en los ejemplos de mi profe, porque no quiero usar cosas de la unidad 3 xd.

El canal con ruido es el 0 (tiene 6294 píxeles en 0 y 6177 en 255; los otros casi ninguno). Lo copio en su propia Mat dentro del recorrido del histograma (línea 38 de mi Principal.cpp):

```cpp
            ruidoso.at<uchar>(i,j) = pixel[0];
```

Filtrado (líneas 80-81):

```cpp
    // 3) Canal 0: mediana 3x3 (Ej-9, l.133), que solo se usará donde hay un impulso (0 o 255)
    medianBlur(ruidoso, mediana, 3);
```

Inversión y reconstrucción (líneas 83-96):

```cpp
    // 4) Deshacer cada canal recorriendo píxeles y armar el orden B, G, R (Ej-3, l.97)
    for(int i=0;i<imagen.rows;i++){
        for(int j=0;j<imagen.cols;j++){
            pixel = imagen.at<Vec3b>(i,j);
            valor = pixel[0];
            if(valor==0 || valor==255)
                valor = mediana.at<uchar>(i,j);
            rojo = 255 - valor;                                                  // canal 0: negativo (Ej-3, l.93)
            azul = ((pixel[1] >> mejorK) | (pixel[1] << (8-mejorK))) & 255;     // canal 1: rotación inversa
            verde = round(255.0*(pixel[2]-minimo[2])/(maximo[2]-minimo[2]));    // canal 2: de [a,b] a [0,255]
            deshecha.at<Vec3b>(i,j) = Vec3b(rojo, azul, verde);                  // orden guardado 0, 1, 2
            restaurada.at<Vec3b>(i,j) = Vec3b(azul, verde, rojo);                // orden B, G, R
        }
    }
```

Y así compruebo el orden, con las 6 permutaciones en un lienzo (líneas 98-108):

```cpp
    // 5) Orden: las 6 permutaciones en un lienzo (Ej-9, l.121-128); solo BGR = (1,2,0) da colores naturales
    for(int p=0;p<6;p++){
        for(int i=0;i<imagen.rows;i++){
            for(int j=0;j<imagen.cols;j++){
                pixel = deshecha.at<Vec3b>(i,j);
                prueba.at<Vec3b>(i,j) = Vec3b(pixel[orden[p][0]], pixel[orden[p][1]], pixel[orden[p][2]]);
            }
        }
        putText(prueba, "BGR = (" + to_string(orden[p][0]) + "," + to_string(orden[p][1]) + "," + to_string(orden[p][2]) + ")",
                Point(10,40), FONT_HERSHEY_SIMPLEX, 1.2, Scalar(255,255,255), 3);
        prueba.copyTo(lienzoOrdenes(Rect((p%3)*imagen.cols, (p/3)*imagen.rows, imagen.cols, imagen.rows)));
    }
```

Contexto: mi programa completo está en "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 3 - Extracción de características/PRUEBA/prueba-josue/Principal.cpp" y los ejemplos de mi profe están en "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 1 - Formación y adquisición de imágenes/EJEMPLOS DE CODIGO-VLADi-unidad1" y "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 2 - Operaciones y preprocesamiento de imágenes/ejemploCODIGOVladiUNIDAD2" (cada Ejemplo-N tiene su Principal.cpp). Puedes leerlos, pero no modifiques ni crees ningún archivo. Respóndeme corto y en español. Empieza tu respuesta diciendo qué modelo eres.
````

**Respuesta real recibida:**
````text
Soy Claude Sonnet 5.5.

Sí, está bien aplicar la mediana solo al canal 0, y ya lo estás haciendo mejor que filtrar todo. Los canales 1 y 2 no tienen ruido, así que filtrarlos solo los desenfocaría. Además aplicas la mediana solo donde el píxel vale 0 o 255 (líneas 88-89), así que el resto del canal 0 queda intacto. El orden también es correcto: quitas el ruido primero (líneas 88-89) y recién después inviertes con `255 - valor` (línea 90). Si invirtieras primero, el sal y pimienta cambiaría de valor y ya no lo detectarías.

Sobre simplificar: casi no hay nada que quitar. La copia a `ruidoso` (línea 38) hace falta porque `medianBlur` necesita una Mat de un solo canal. Y la mediana 3x3 corrige un impulso aislado, pero fallaría si hubiera 5 o más impulsos juntos en una misma ventana. Con unos 6000 píxeles en 0 y 6000 en 255, eso es poco probable.

Sobre comprobar el orden BGR: el lienzo con las 6 permutaciones es la forma más simple y no necesita nada de la unidad 3. `restaurada` usa `Vec3b(azul, verde, rojo)`, que corresponde a (1,2,0), la misma permutación que debe verse natural en el lienzo. Puedes defenderlo así: si el recuadro "BGR = (1,2,0)" de `ordenes.png` se ve igual que `restaurada.png`, el orden está bien.

No compilé ni ejecuté el programa. Solo revisé el código, así que falta que confirmes en `ordenes.png` que el recuadro (1,2,0) se ve natural.
````

**Recomendaciones aceptadas:**
- Aplicar la mediana solo al canal 0 y solo en los impulsos.
- Comprobar el orden con el lienzo de 6 permutaciones y que el recuadro (1,2,0) coincida con `restaurada.png`.

**Recomendaciones descartadas** (dos afirmaciones incorrectas):
- "Si invirtieras primero ya no lo detectarías." Es falso: invertir convierte 0 en 255 y 255 en 0, así que los impulsos siguen en los extremos. Además $\mathrm{med}(255 - x) = 255 - \mathrm{med}(x)$, así que el orden de esos dos pasos no cambia el resultado.
- "`medianBlur` necesita una Mat de un solo canal." Es falso: también filtra imágenes de 3 canales, canal por canal. La copia a `ruidoso` sirve para filtrar solo el canal con ruido.

**Cambios realizados:** ninguno.

**Verificación posterior:**
- En `ordenes.png`, el recuadro BGR = (1,2,0) es el único con colores naturales y coincide con `restaurada.png`.
- Fuera del programa, con Python, comprobé que la mediana 3×3 deja 0 impulsos sin corregir.

## Simulación de calificación (Claude Opus 5.5, modo agente)

**Datos:**
- **Modelo:** Claude Opus 5.5 (`claude-opus-5-5`). Se lanzó como agente con el alias `opus` del Agent tool de Claude Code y así se identificó en su respuesta.
- **Fecha y hora:** 2026-12-01 16:58:26 −05; duró 532 s (unos 9 min).
- **Qué hizo:** 23 acciones: leer archivos, mirar imágenes, y compilar y ejecutar en una carpeta temporal.
- **Qué revisó:** `CODIGO/Principal.cpp`, los resultados, las imágenes y los documentos, frente a la rúbrica del enunciado y los ejemplos del docente.
- **Antes de la simulación:** copié la versión final a `CODIGO/Principal.cpp` y la probé:
  - compilada en una carpeta temporal, dio la misma salida que `resultados.txt` y las mismas 6 imágenes;
  - prueba de ida y vuelta (con Python, fuera de la solución): volver a aplicar las operaciones del firmware a `restaurada.png` reproduce lo guardado en 307200/307200 píxeles del canal 1, en 294729/294729 del canal 0 (los que no son impulso) y en 307200/307200 del canal 2.

**Prompt textual enviado:**
````text
Hola, necesito que actúes como mi docente de Visión por Computador (UPS, Unidades 1 y 2) y califiques mi evaluación práctica «Fila A – Los canales alterados» siguiendo estrictamente la rúbrica oficial. Sé exigente y honesto, como lo sería el profe: no me regales puntos y, si algo no cumple, dime qué falta.

Rúbrica (10 puntos):

| Criterio | Pts. | Completo | Parcial (mitad) | Insuficiente (0) |
|---|---|---|---|---|
| Resultado correcto | 3 | Tabla y foto restaurada correctas | Error en un canal | Incorrecto o ausente |
| Código funcional y recorrido de píxeles | 2 | Corre con su imagen; recorrido propio donde se pide | Corre con ajustes o usa una función dudosa | No corre o usa técnicas no permitidas |
| Bitácora de hipótesis | 2 | Al menos 2 hipótesis con evidencia propia, una descartada | Hipótesis sin evidencia | Ausente o genérica |
| Explicación según lo visto en clase | 1 | Justifica cada operación con su imagen | Explicación genérica | Ausente |
| Descripción matemática | 1 | Fórmulas de cada etapa | Incompleta | Ausente |
| Defensa escrita (archivo LEEME) | 1 | Respuestas correctas con sus valores | Una correcta | Ninguna correcta |

Si en una defensa oral no puede explicar su propio código, el resultado y el código se califican como máximo con la mitad. Usar IA y declararlo no resta puntos; no declararla resta 1 punto.

Mi carpeta es "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 3 - Extracción de características/PRUEBA/prueba-josue". Ahí están:
- el enunciado completo: ARCHIVOS/Evaluacion_Fila_A.pdf;
- mi LEEME con las preguntas de defensa y mi imagen alterada: ARCHIVOS/Saenz_Arias_Josue_Gabriel/;
- mi código final: CODIGO/Principal.cpp (se compila con el Makefile de la carpeta principal);
- los resultados: resultados.txt, restaurada.png, histograma_0.png, histograma_1.png, histograma_2.png, rotaciones.png y ordenes.png;
- los documentos que irán al PDF: BITACORA_HIPOTESIS.md, EXPLICACION_MATEMATICA.md, DEFENSA_ESCRITA.md y CONSULTAS_IA.md (el PDF final todavía no está armado).

Los ejemplos del profe, para juzgar lo visto en clase, están en "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 1 - Formación y adquisición de imágenes/EJEMPLOS DE CODIGO-VLADi-unidad1" y "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 2 - Operaciones y preprocesamiento de imágenes/ejemploCODIGOVladiUNIDAD2".

Puedes leer todo y mirar las imágenes. Si quieres compilar y ejecutar, hazlo solo en "/tmp/claude-1000/-home-josue-Escritorio-Escritorio-UNIVERSIDAD-VISION-VISION-MATERIAL-EJEMPLOS-CODIGO/bc26af4d-3de4-4dae-9dff-f6f03b2147e6/scratchpad/calificacion" y sin ventanas, por ejemplo:

cd "/tmp/claude-1000/-home-josue-Escritorio-Escritorio-UNIVERSIDAD-VISION-VISION-MATERIAL-EJEMPLOS-CODIGO/bc26af4d-3de4-4dae-9dff-f6f03b2147e6/scratchpad/calificacion" && g++ "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 3 - Extracción de características/PRUEBA/prueba-josue/CODIGO/Principal.cpp" -o vision_eval.bin `pkg-config --cflags --libs opencv5` && QT_QPA_PLATFORM=offscreen timeout 60 ./vision_eval.bin "/home/josue/Escritorio/Escritorio/UNIVERSIDAD-VISION/VISION-MATERIAL/EJEMPLOS-CODIGO/C-plus-plus-es-clave/UNIDAD 3 - Extracción de características/PRUEBA/prueba-josue/ARCHIVOS/Saenz_Arias_Josue_Gabriel/Saenz_Arias_Josue_Gabriel_A.png"

(el programa se queda esperando en waitKey; el timeout lo corta). No modifiques, borres ni crees nada dentro de mi carpeta.

Devuélveme: 1) una tabla criterio → puntaje → justificación con evidencia concreta; 2) el total sobre 10; 3) qué tendría que cambiar para el puntaje completo, solo si hace falta; 4) dos preguntas que me harías en la defensa oral. En español y en no más de 400 palabras. Empieza diciendo qué modelo eres.
````

**Respuesta real recibida:**
````text
Soy Claude Opus 5.5 (claude-opus-5-5).

Compilé `CODIGO/Principal.cpp` con `-Wall -Wextra` y no dio ninguna advertencia. Lo ejecuté con tu PNG: la salida y las 6 imágenes salen idénticas byte a byte a las tuyas, y una restauración que hice por mi cuenta coincide píxel a píxel.

| Criterio | Pts | Justificación |
|---|---|---|
| Resultado | 3/3 | La tabla es correcta (c0 inversión + ruido → R; c1 rotación k=5 → B; c2 compresión [92,161] → G) y la foto sale con colores naturales. El 161 cae en la placa amarilla (G≈255) y el 92 junto al collar rojo, lo que respalda el rango. No queda ningún impulso. |
| Código | 2/2 | Corre con tu imagen. Las 8 rotaciones y la inversa usan doble `for` y `at<>` (l.61–79 y 93). Solo usas `medianBlur`, `line`, `putText` y `copyTo`, vistos en Ej-4/5/9. |
| Bitácora | 2/2 | Siete hipótesis. H3 (k=4, D=28,94) y H5 (orden 0,1,2: césped magenta) quedan descartadas con evidencia propia. |
| Explicación | 1/1 | Cada etapa cita Ej-2/3/4/5/9 (comprobé las líneas) y su imagen. Admites que rotar y expandir no salen de clase. |
| Matemática | 1/1 | Fórmulas de histograma, rotl/rotr, D(k), mediana selectiva, expansión y composición final. |
| Defensa | 1/1 | (117,111,110); 01110001, 11001111 y 10001100 con la inversa de cada canal. Los verifiqué a mano. |

**Total: 10/10**, siempre que el PDF quede completo y apruebes la defensa oral.

**Para conservar el 10:**
1. Pon en el PDF `histograma_0/2`, `rotaciones.png`, `ordenes.png` y la restaurada. Sin las imágenes, la bitácora queda en «hipótesis sin evidencia» (1/2).
2. Declara la IA con la tabla de 6 campos del enunciado y copia textualmente los prompts de las dos sesiones principales. Hoy solo están los 3 del revisor y el apartado «Prompts: A continuación…» quedó vacío. Un profe estricto podría restarte 1.
3. Recomendable:
   - escribir «(≡ 3 a la derecha)» junto a k=5;
   - una frase de por qué mediana y no Gauss;
   - evidencia directa en H7: en el canal 0 crudo el perro da ≈243 y el cielo ≈66;
   - corregir la fecha 2024-06-05 de la línea 4.

**Preguntas de defensa oral:**
1. Calcula a mano `(207 >> 5) | (207 << 3)` sin el `& 255`: ¿qué número sale, qué corrige el `& 255` y por qué la k correcta es la de menor diferencia entre vecinos?
2. Si el canal 2 guardado vale 140, ¿qué valores originales de G pudieron producirlo y por qué tu 177 no es exacto?

**Riesgo:** según tu propia declaración, la IA escribió el código y los documentos. Si en la oral no explicas tu código, el resultado y el código bajan a la mitad y quedarías con 7,5/10.

No pude verificar la clave del docente ni el PDF, que aún no existe. El Makefile compila `./Principal.cpp`, no `CODIGO/Principal.cpp`; hoy solo difieren en 2 comentarios.
````

**Recomendaciones aceptadas** (quedan pendientes; no cambian el código):
- Poner en el PDF, junto a la bitácora, `histograma_0.png`, `histograma_2.png`, `rotaciones.png`, `ordenes.png` y `restaurada.png`.
- Completar en el PDF la tabla de declaración de IA de 6 campos con los prompts copiados textualmente.
- Corregir la fecha de la línea 4 de `CODIGO/Principal.cpp`: dice 2024-06-05 y la evaluación es del 2026-12-01.

**Recomendaciones opcionales, no aplicadas:**
- Añadir «(≡ 3 a la derecha)» en la tabla. La equivalencia ya está en `EXPLICACION_MATEMATICA.md`.
- Añadir una frase de por qué mediana y no Gauss.
- Añadir la evidencia directa para H7.

**Afirmación inexacta:** "hoy solo difieren en 2 comentarios". Al terminar la revisión, `CODIGO/Principal.cpp` se diferenciaba de `Principal.cpp` en las 2 líneas de encabezado y en la posición de las llaves. El estudiante las editó a las 17:06, durante la revisión. La lógica es la misma.

**Cambios realizados:** ninguno, ni en el código ni en los documentos.

**Verificación posterior:**
- `CODIGO/Principal.cpp`, ya con los cambios del estudiante, compila con `-Wall -Wextra` sin advertencias.
- Ejecutado en una carpeta temporal, da la misma salida que `resultados.txt` y las mismas 6 imágenes.
- Confirmé lo de los extremos del canal 2:
  - los 2 píxeles con valor 161 se restauran a amarillo, BGR ≈ (0, 255, 253);
  - los 2 con valor 92 se restauran a rojo oscuro, con G = 0.

## Participación y verificación del estudiante


- Qué comprendí: Comprendí que no era necesario aplicar un filtro a toda la imagen, sino analizar cada canal por separado para identificar qué operación había sufrido. Mediante los histogramas pude entender cómo identificar el ruido sal y pimienta y la compresión del rango dinámico.

La parte que más me costó comprender fue la rotación circular de bits, principalmente el funcionamiento de los operadores `>>`, `<<`, `|` y `& 255`. Entendí que este último permite conservar únicamente los ocho bits correspondientes a la intensidad del píxel.

También comprendí por qué se utiliza el filtro de mediana en lugar de un filtro gaussiano para tratar el ruido impulsivo y cómo se puede recuperar aproximadamente el rango dinámico mediante una regla de tres.

Finalmente, entendí que OpenCV trabaja con el orden BGR y que, mediante los recorridos de píxeles y las seis combinaciones posibles de los canales, se puede determinar cuál representa los colores naturales de la imagen.

- Qué modifiqué yo: Con asistencia de Claude Code, se reemplazó la cabecera general de OpenCV por las librerías específicas necesarias, se eliminaron las funciones `split` y `merge` para trabajar directamente con `Vec3b` y se utilizó un recorrido para representar los valores en binario.

También solicité simplificar la estructura del programa, mantener las operaciones dentro del `main` y utilizar los recorridos de píxeles con `for` y `at`, como hemos trabajado en clase.

Se modificó la selección del número de bits de rotación para que el programa determine el valor de k mediante la comparación entre píxeles vecinos, en lugar de establecerlo directamente en el código.

Las modificaciones del código se realizaron con asistencia de IA, siguiendo los criterios académicos y las restricciones que proporcioné.


- Qué comprobé por mi cuenta y cómo (por ejemplo: ejecuté `make run`, revisé los valores de defensa, calculé a mano los binarios): Ejecuté el programa mediante `make run` y revisé que la imagen restaurada presentara colores naturales. Comparé los histogramas de los tres canales y las imágenes generadas al probar las diferentes rotaciones y combinaciones de canales.

Comprobé que la rotación de cinco bits hacia la derecha produce la menor diferencia media entre píxeles vecinos y que el orden (1, 2, 0) permite recuperar correctamente los colores de la fotografía.

También revisé los valores solicitados en las preguntas de defensa, realizando las operaciones de inversión, rotación circular y expansión del rango dinámico.

Finalmente, comparé las funciones y librerías utilizadas con los ejemplos proporcionados por el docente, para comprobar que la solución se mantenga dentro de los contenidos de las unidades 1 y 2.

