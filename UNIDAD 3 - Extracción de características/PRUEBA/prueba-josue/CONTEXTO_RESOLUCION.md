# Fila A — Los canales alterados
## Datos comprobados el 1 de diciembre de 2026
Entrada exclusiva: ARCHIVOS/Saenz_Arias_Josue_Gabriel/Saenz_Arias_Josue_Gabriel_A.png. PNG RGB de 640 x 480, leído en BGR por OpenCV; 307200 píxeles.
SHA-256: d961827e1e68309735a0ff84d95966c88ba4a45a1153a707387bf9d6d9a9f52f.
Entorno: CachyOS, OpenCV C++ 5.0.0. Compilar y ejecutar: make run.
Skill consultada: ~/.claude/skills/vision-ups-u1-u2/SKILL.md y FUENTES.md.

## Resultado
| Canal guardado (OpenCV) | Alteración | Parámetro | Original |
|---|---|---|---|
| 0 | Inversión y ruido impulsivo | 255-p; mediana selectiva 3x3 | R |
| 1 | Rotación circular a izquierda | k=5; inversa derecha 5 | B |
| 2 | Compresión lineal | rango observado [92,161] | G |

## Bitácora de hipótesis
1. Canal 0: histograma con H(0)=6294 y H(255)=6177; 12471 extremos (4,0596% del total). Los otros canales tienen 20 y 0 extremos respectivamente. Se invierte y se reemplazan exclusivamente los extremos por la mediana 3x3 del canal invertido. Evidencia: histograma_0.png, canal_0.png, rojo_corregido.png. Los extremos genuinos no se distinguen con certeza de los impulsos.
2. Canal 1: hipótesis descartada: rotación inversa 4 bits. Diferencia media absoluta entre píxeles vecinos (horizontal y vertical) 28,5595; con rotación 5 es 8,62267. Sin rotación 82,4612. Evidencia: rotacion_4.png frente a rotacion_5.png y resultados.txt. Se probaron todas las rotaciones de 0 a 7. La diferencia es un indicador simple de continuidad espacial, no un descriptor de U3.
3. Canal 2: histograma limitado a [92,161], 70 intensidades posibles, sin extremos 0/255. Se expande a [0,255]. Evidencia: histograma_2.png y verde_expandido.png. El rango observado es una estimación del rango de firmware; cuantización y compresión impiden recuperación exacta de cada intensidad original.
4. Orden: hipótesis descartada BGR=(0,1,2) tras las inversas, que produce césped magenta. BGR=(1,2,0) produce césped verde, cielo azul y pelaje negro/marrón. Evidencia: hipotesis_orden_012.png y restaurada.png. La comparación preliminar de las seis permutaciones está en comparacion_ordenes.png, generada por diagnóstico exploratorio Python, no por el programa final C++.

## Descripción matemática
Sea p_c(x,y) el valor guardado de canal c, y M3 la mediana de una ventana 3x3 sobre el negativo N=255-p_0.
R(x,y)=N(x,y) si p_0 no es 0 ni 255; M3(N)(x,y) si p_0 es 0 o 255.
B(x,y)=((p_1 >> 5) | (p_1 << 3)) & 255.
G(x,y)=saturar_0_255(redondear(255*(p_2-92)/69)).
I_restaurada(x,y)=(B,G,R).
La rotación es reversible sin pérdida; la expansión y el filtro son estimaciones por cuantización y pérdida de información.

## Defensa escrita
1. En x=51, y=52 el valor restaurado BGR es (117,111,110). El valor guardado es (145,174,122). Se accede con at<Vec3b>(52,51).
2. En x=160, y=118 los canales guardados son:
- c0=113=01110001; 255-113=142=10001110 (R); no requiere mediana porque no es extremo.
- c1=207=11001111; rotación derecha 5: 01111110=126 (B).
- c2=140=10001100; 255*(140-92)/69=177,3913 -> 177=10110001 (G).
Resultado restaurado BGR=(126,177,142).

## Fuentes del curso
Según FUENTES.md de la skill: Ejemplo 2, recorrido manual con at<Vec3b> líneas 73-80; Ejemplo 3, negativo/intercambio de canales líneas 77-101; Ejemplo 4, histograma por conteo y line líneas 42-76; Ejemplo 5 y 9, medianBlur. La rotación manual es exigencia del enunciado.
Fundamentos de conformación de imágenes, pp. 1-2: matrices, ocho bits, niveles de intensidad y canales RGB.

## Pendiente antes de entregar
- Revisar personalmente la solución y ejecutar make run.
- Incorporar código Principal.cpp, tabla, imagen, bitácora con imágenes, matemática y defensa al PDF.
- Declarar el uso de Claude
- Nombre exigido: Saenz_Arias_Josue_Gabriel_Fila_A.pdf.
- No se ha subido nada al AVAC.
