# Defensa escrita (preguntas del LEEME)

Los valores salen de la ejecución real de `make run`; los guarda `resultados.txt`. En OpenCV se accede con `at(fila, columna)`, así que el píxel (x, y) se lee como `at<Vec3b>(y, x)`.

## 1. Valor (B, G, R) del píxel x = 51, y = 52 de la imagen restaurada

**BGR = (117, 111, 110)**

En la imagen alterada ese píxel vale (145, 174, 122).
- **B**: viene del canal 1. 174 = 10101110; rotado 5 bits a la derecha da 01110101 = **117**.
- **G**: viene del canal 2. round(255·(122 − 92)/69) = round(110,87) = **111**.
- **R**: viene del canal 0. 255 − 145 = **110**. El 145 no es un impulso, así que la mediana no interviene.

## 2. Píxel x = 160, y = 118 de la imagen ALTERADA, en binario

| Canal guardado | Decimal | Binario | Operación deshecha | Resultado |
|---|---|---|---|---|
| 0 | 113 | 01110001 | **inversión**: 255 − 113 = 142; en 8 bits invierte cada bit, 01110001 → 10001110 | R = 142 |
| 1 | 207 | 11001111 | **rotación**: 5 bits a la derecha; los 5 bits bajos 01111 pasan al frente, 01111\|110 = 01111110 | B = 126 |
| 2 | 140 | 10001100 | **compresión**: round(255·(140 − 92)/69) = round(177,39) = 177 = 10110001 | G = 177 |

Píxel restaurado: **BGR = (126, 177, 142)**. El 113 del canal 0 no es 0 ni 255, así que en este píxel no hizo falta la mediana.

**Comprobación inversa** (volver a alterar el píxel restaurado):
- 255 − 142 = 113.
- Rotar 126 cinco bits a la izquierda: (01111110 ≪ 5 | 01111110 ≫ 3) & 255 = 11001111 = 207.
- round(92 + 177·69/255) = round(139,89) = 140.

Coincide con los valores guardados.
