# Guía de consulta para el examen (Unidades 1 y 2)

Para leer sin Internet. Todo lo que dice aquí sobre el docente sale de leer sus 13 programas en `UNIDAD 1…4/…VLAD…/`. La solución de referencia es [`Principal.cpp`](Principal.cpp) y su informe es [`INFORME.md`](INFORME.md).

---

## 1. Cómo programa el docente

### 1.1 Inventario de sus ejemplos

| U | Ejemplo | Qué enseña | Funciones que usa |
|---|---|---|---|
| 1 | **0** Estructura básica C++ | Proyecto en `.hpp` y `.cpp`, una clase y un parámetro por defecto | `class Utilidades`, `serieFibonacci(int = 17)`; Makefile: `g++ Utilidades.cpp Principal.cpp -o vision.bin` |
| 1 | **1** Carga y análisis | Cargar, leer propiedades, recorrer una carpeta, escribir CSV, punteros | `imread`, `resize(…,Size(),0.7,0.7)`, `namedWindow`, `imshow`, `waitKey(0)`, `cols/rows/channels()`, `empty()`, `filesystem::directory_iterator`, `ofstream`, `stringstream`, `new int[3]` / `delete []` |
| 1 | **2** Escala de grises y vídeo | Formación de la imagen (archivos PBM P1, PGM P2, PPM P3 en texto), gris calculado a mano, cámara | `cvtColor(BGR2GRAY)`, `Mat::zeros`, `at<Vec3b>` → `at<uchar>`, `VideoCapture(0)`, `flip(frame,frame,1)`, `WINDOW_FREERATIO` |
| 1 | **3** HSV y binarización por color | Espacios HSV y Lab, barras deslizantes, máscara por color | `cvtColor(BGR2HSV / BGR2Lab)`, `createTrackbar`, `setTrackbarPos`, `getTrackbarPos`, `inRange`, `clone()` |
| 2 | **4** Ecualización | Histograma a mano y ecualización | `equalizeHist`, `int *histo = new int[256]`, `line`, `putText`, `imwrite`, `ofstream "histo.csv"` |
| 2 | **5** CLAHE y convolución | Ecualización local, mediana, diferencia entre cuadros, lienzo | `createCLAHE`, `setClipLimit(40)`, `setTilesGridSize(Size(8,8))`, `apply`, `medianBlur(…,5)`, `absdiff`, `copyTo(lienzo(Rect(…)))` |
| 2 | **6** Gauss y Sobel | Suavizado y gradiente | `GaussianBlur(…,Size(5,5),1.73,1.73)`, `Sobel(…,CV_16S,1,0,3,1,0)`, `convertScaleAbs`, `addWeighted(gX,0.5,gY,0.5,0,…)` |
| 2 | **7** Morfología | Laplaciano y erosión | `Laplacian(…,CV_16S,5,1,0)`, `getStructuringElement(MORPH_CROSS,…)`, `morphologyEx(…,MORPH_ERODE,…)` |
| 2 | **8** Canny | Bordes con histéresis | `Canny(gris, canny, 50, 50*barra/100, 3, 0)` |
| 2 | **9** Sal y pimienta | Ruido impulsivo y su filtrado | `generarRuido(p, tipo, img)` con `mt19937` y `uniform_int_distribution` (comentado como "Generado con Gemini"), `medianBlur(…,5)` |
| 3 | **11** Momentos de Hu | Centroide, invariantes de Hu, distancia a un patrón | `moments(binaria,true)`, `HuMoments`, distancia euclídea frente a `momentosBase[7]` |
| 4 | **10** Contornos y firma | Contornos y firma de distancias al centroide | `Canny(…,120,360,5)`, `findContours(RETR_TREE, CHAIN_APPROX_NONE)`, `drawContours` |

Las hojas `Ejemplo-Detección-Bordes-Sobel.xlsx` y `Ejemplo-Padding.xlsx` calculan la convolución a mano (ver §6). Los ejemplos 10 y 11 están numerados al revés de las unidades.

**En el examen de la Unidad 2 no se puede usar** OCR, `findContours`, `connectedComponents` ni nada de U3–U4 (`moments`, `HuMoments`, `drawContours`, firmas). Canny, Sobel, Laplaciano y morfología sí son de la Unidad 2.

### 1.2 Estructura del proyecto y compilación

- Una carpeta por ejemplo con `Principal.cpp` y `CMakeLists.txt` (en los primeros, también un `Makefile`). El ejecutable siempre se llama `vision.bin` y el proyecto CMake, `vision`.
- Compila en `build/` y **ejecuta desde ahí**, por eso sus rutas empiezan con `../` (`imread("../Imagen1.jpeg", IMREAD_GRAYSCALE)`).
- Su `CMakeLists.txt` apunta a su propio OpenCV (`/home/vlarobbyk/...`). En tu equipo esa línea sobra porque `find_package(OpenCV)` encuentra OpenCV 5.0.0 en `/usr/lib/cmake/opencv5`. Añade `imgcodecs` a los componentes si usas `imread` o `imwrite`.
- A mano, sin CMake (ambos comandos probados en tu equipo):
  - Bash/Zsh: `g++ -std=c++17 Principal.cpp $(pkg-config --cflags --libs opencv5) -o vision.bin`
  - Fish: `g++ -std=c++17 Principal.cpp (pkg-config --cflags --libs opencv5 | string split -n " ") -o vision.bin`

### 1.3 La cabecera que copia en todos sus programas

Es idéntica en todos, salvo en el Ej-0 y en el Ej-9 (que añade `<chrono>`). Cópiala tal cual:

| `#include` | Para qué sirve en la práctica |
|---|---|
| `<iostream>` | `cout`, `endl` |
| `<cstring>`, `<cstdlib>` | Cadenas y utilidades de C (casi no las usa) |
| `<cmath>` | `sqrt`, `pow`, `fabs` |
| `<vector>` | `vector<Mat>`, `vector<string>` |
| `<random>` | Ruido aleatorio (Ej-9) |
| `<filesystem>` | `directory_iterator`, `create_directories`, `path(...).stem()` |
| `<sstream>`, `<fstream>` | `stringstream`; `ofstream` para escribir CSV |
| `opencv2/core/core.hpp` | `Mat`, `Vec3b`, `Scalar`, `Size`, `Point`, `Rect`, `split`, `meanStdDev`, `normalize` |
| `opencv2/highgui/highgui.hpp` | `namedWindow`, `imshow`, `waitKey`, barras deslizantes |
| `opencv2/imgproc/imgproc.hpp` | `cvtColor`, filtros, `threshold`, `equalizeHist`, `line`, `putText` |
| `opencv2/imgcodecs/imgcodecs.hpp` | `imread`, `imwrite` |
| `opencv2/video/…`, `videoio/…` | `VideoCapture` (cámara) |

Después vienen siempre `using namespace std;` y `using namespace cv;`.

### 1.4 Estilo (lo que conviene imitar)

- Escribe `int main(int argc, char *argv[]){ … return 0; }`, aunque nunca usa `argv`. Abre la llave en la misma línea y no pone espacios en el `for`: `for(int i=0;i<img.rows;i++){`.
- Usa **`i` para filas y `j` para columnas**, con `img.at<uchar>(i,j)` o `img.at<Vec3b>(i,j)`. Nunca usa `ptr<>` ni nombra los índices `x`, `y`.
- Lee el píxel en una variable y luego opera: `pixelColor = frame.at<Vec3b>(i,j); gris.at<uchar>(i,j) = (pixelColor[0]+pixelColor[1]+pixelColor[2])/3;`
- Muestra los resultados con `namedWindow(nombre, WINDOW_AUTOSIZE)` + `imshow` + `waitKey(0)` + `destroyAllWindows()`. En vídeo usa `while(3==3){ … if(waitKey(23)==27) break; }` (27 = ESC).
- **Lienzo** (mosaico): `Mat::zeros(Size(w*3, h*2), CV_8UC3)`, y luego `cvtColor(gris, tmp, COLOR_GRAY2BGR); tmp.copyTo(lienzo(Rect(x, y, w, h)));`
- Colores con 3/23/233: `Scalar(3,3,233)` (rojo), `Scalar(23,23,233)`, `Scalar(233,233,33)`, `Scalar(3,233,233)` (amarillo). Texto: `putText(img, "Texto", Point(10,70), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(...))`.
- Maneja la memoria a mano con `int *histo = new int[256]; … delete [] histo;` y hace casts estilo C: `(double)histo[j]`.
- Guarda datos con `ofstream f("histo.csv", ios::out); f << x << endl; f.close();`
- Las variables que comparte con el callback de una barra son globales (`Mat element;`). El callback tiene la firma `void eventoTrack(int v, void *data)`.
- Constantes con `#define` (`#define RUIDO_SAL 0`).

### 1.5 Vocabulario de variables del docente

| Nombre | Qué guarda |
|---|---|
| `imagen`, `img1`, `frame` | Imagen leída o cuadro de vídeo |
| `gris`, `grisF` | Gris por promedio y gris ponderado |
| `hsv`, `lab`, `binaria` | Conversiones de color y máscara de `inRange` |
| `pixel` (int), `pixelColor` (Vec3b), `promedio` | Valor del píxel actual |
| `negativo`, `pixelNegativo` | Imagen y píxel transformados |
| `histo`, `histograma`, `maximo`, `valor`, `lienzo` | Histograma y su dibujo |
| `equalizada`, `equalizadaCLAHE`, `clahe` | Ecualizaciones |
| `media`, `resta`, `anterior`, `tmp` | Mediana, diferencia entre cuadros, auxiliar |
| `imgGauss`, `gX`, `gY`, `gXPos`, `gYPos`, `gradiente` | Gauss y Sobel |
| `laplaciano`, `laplacianoAbs`, `element`, `operacion`, `canny`, `lowThreshold` | Laplaciano, morfología y Canny |
| `imgRuidoSal`, `imgRuidoSuavizada`, `porcentaje` | Ruido impulsivo y su filtrado |
| `momentos`, `centroide`, `momentosHU`, `dis` / `puntos`, `jerarquia`, `bordes` | U3 / U4 (no permitidas en el examen de U2) |

### 1.6 Detalles de su código (para no copiar errores)

- Ej-2 crea `gris` con el tamaño de `frame` antes de leer el primer cuadro (0×0) y lo vuelve a crear dentro del bucle. No falla, pero el primer `zeros` no sirve.
- Ej-3 abre la ventana `"Negativo"`, pero muestra la imagen en `"Nagativo"` (errata), así que aparece una ventana extra.
- Ej-9 recibe un `tipo` (`RUIDO_SAL` / `RUIDO_PIMIENTA`) que no usa: solo pone sal (255). La pimienta sería poner 0.
- Ej-10 recibe `centroid` como parámetro en `dibujarFirma`, pero usa el global `centroide`.
- Ej-11 usa un umbral de distancia fijo (`3.54243e+06`) calibrado con `Promedio.csv`.

---

## 2. Plantilla para empezar el examen

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.16)
project(vision LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(OpenCV REQUIRED COMPONENTS core imgproc imgcodecs highgui)
add_executable(vision.bin Principal.cpp)
target_include_directories(vision.bin PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(vision.bin PRIVATE ${OpenCV_LIBS})
```

`Principal.cpp` mínimo (la cabecera completa del docente va arriba):

```cpp
int main(int argc, char *argv[]){
    vector<string> rutas;
    for(int k=1;k<argc;k++) rutas.push_back(argv[k]);   // ./vision.bin a.png b.png ...

    for(int k=0;k<(int)rutas.size();k++){
        Mat imagen = imread(rutas[k]);
        if(imagen.empty()){ cout << "No se pudo leer " << rutas[k] << endl; continue; }
        cout << imagen.cols << "x" << imagen.rows << " canales=" << imagen.channels()
             << " tipo=" << typeToString(imagen.type()) << endl;
        imshow("Imagen " + to_string(k), imagen);
    }
    waitKey(0);
    destroyAllWindows();
    return 0;
}
```

Compila: `mkdir build && cd build && cmake .. && make && ./vision.bin ../../archivos/practica/practica_1.png`

---

## 3. `cv::Mat` y acceso a píxeles

| Tipo de `Mat` | Tipo C++ del píxel | Acceso | Ejemplo |
|---|---|---|---|
| `CV_8UC1` (gris) | `uchar` (0–255) | `img.at<uchar>(i,j)` | Ej-2, Ej-4 |
| `CV_8UC3` (color) | `Vec3b` = 3 `uchar` en orden **B, G, R** | `img.at<Vec3b>(i,j)[c]` | Ej-2, Ej-3 |
| `CV_16S` (Sobel) | `short` (con signo) | `img.at<short>(i,j)` | Ej-6 |
| `CV_32F` | `float` | `img.at<float>(i,j)` | — |

- `at(i,j)` recibe (**fila, columna**) = (y, x). En cambio, `Point(x, y)` y `Size(ancho, alto)` van al revés.
- `img.rows` es el alto (número de filas), `img.cols` el ancho y `img.channels()` el número de canales.
- Recorrido con punteros (más rápido, mismo resultado):

```cpp
for(int i=0;i<imagen.rows;i++){
    Vec3b *fila = imagen.ptr<Vec3b>(i);      // puntero al inicio de la fila i (uchar* si es gris)
    for(int j=0;j<imagen.cols;j++){
        Vec3b pixelColor = fila[j];          // equivale a imagen.at<Vec3b>(i,j)
    }
}
// Con el puntero crudo: imagen.data[i*imagen.step + 3*j + c]  (c = 0 B, 1 G, 2 R)
```

---

## 4. Funciones OpenCV de U1–U2

| Función | Para qué | Nota |
|---|---|---|
| `imread(ruta)` / `imread(ruta, IMREAD_GRAYSCALE)` | Cargar | Sin bandera carga en BGR, 3 canales. Comprueba `empty()`. |
| `imwrite("x.png", img)` | Guardar | PNG no pierde información. |
| `cvtColor(src, dst, COLOR_BGR2GRAY / BGR2HSV / GRAY2BGR)` | Cambiar espacio de color | En OpenCV, H va de 0 a 180. |
| `split(img, vector<Mat>&)` / `merge` | Separar o unir canales | |
| `inRange(hsv, Scalar(lo), Scalar(hi), mascara)` | Binarizar por rango de color | Ej-3 |
| `threshold(src, dst, T, 255, THRESH_BINARY)` | Umbral fijo | Pone 255 si el valor es mayor que T. |
| `threshold(src, dst, 0, 255, THRESH_BINARY \| THRESH_OTSU)` | Umbral automático de Otsu | Devuelve T. Solo acepta 8 bits y 1 canal. |
| `normalize(src, dst, 0, 255, NORM_MINMAX)` | Estirar el contraste | Una imagen constante queda toda en 0. |
| `equalizeHist(src, dst)` | Ecualizar | Ej-4 |
| `createCLAHE()` → `setClipLimit`, `setTilesGridSize`, `apply` | Ecualización local | Ej-5 |
| `blur(src, dst, Size(k,k))` | Media | Para ruido gaussiano. |
| `GaussianBlur(src, dst, Size(5,5), 1.73, 1.73)` | Gauss | Ej-6. El kernel debe ser impar. |
| `medianBlur(src, dst, 5)` | Mediana | Para ruido impulsivo (Ej-9). k impar; con k > 5 solo admite 8 bits. |
| `Sobel`, `convertScaleAbs`, `addWeighted` | Gradiente | Ej-6 |
| `Laplacian`, `Canny` | Bordes | Ej-7, Ej-8 |
| `getStructuringElement`, `morphologyEx`, `erode`, `dilate` | Morfología | Ej-7 |
| `meanStdDev(img, media, desv)` | Media y desviación por canal | Valores en `media[c]` y `desv[c]`. |
| `minMaxLoc(img, &mn, &mx)` | Mínimo y máximo | 1 canal. |
| `countNonZero(binaria)` | Contar píxeles blancos | |
| `absdiff(a, b, d)` | \|a − b\| | Ej-5 |
| `line`, `rectangle`, `circle`, `putText` | Dibujar | |

---

## 5. Fragmentos reutilizables

**Patrón por módulo y conteo por grupo** (núcleo del examen):

```cpp
int grupo(int i, int j, int patron){       // 0 columnas, 1 filas, 2 ajedrez
    if(patron==0) return j%2;
    if(patron==1) return i%2;
    return (i+j)%2;
}
// Otros patrones posibles: bloques 2x2 ((i/2+j/2)%2), pares de columnas ((j/2)%2), periodo 3 (j%3)
```

**Separar la imagen intercalada** (compactar): está completo en `separar()` de `Principal.cpp`. La idea es que con filas el píxel va a `(i/2, j)` y con columnas o ajedrez a `(i, j/2)`. Reserva `(n+1)/2` por si la dimensión es impar.

**Histograma a mano** (como el Ej-4):

```cpp
int histo[256] = {0};
for(int i=0;i<gris.rows;i++)
    for(int j=0;j<gris.cols;j++)
        histo[gris.at<uchar>(i,j)]++;
for(int v=0;v<256;v++) if(histo[v]>0) cout << v << ":" << histo[v] << " ";
```

**Media y desviación a mano** (lo mismo que hace `meanStdDev`):

```cpp
double suma = 0, suma2 = 0, n = gris.rows*gris.cols;
for(int i=0;i<gris.rows;i++)
    for(int j=0;j<gris.cols;j++){ double v = gris.at<uchar>(i,j); suma += v; suma2 += v*v; }
double media = suma/n, desv = sqrt(suma2/n - media*media);
```

**Píxel gris**: `pixelColor[0]==pixelColor[1] && pixelColor[1]==pixelColor[2]`

**Normalizar a mano**: `s = 255.0*(r - minimo)/(maximo - minimo)` (comprueba que `maximo > minimo`).

**Negativo**: `Mat neg = 255 - gris;` o, píxel a píxel, `255 - gris.at<uchar>(i,j)`.

**Polaridad automática** (el texto ocupa menos área que el fondo):

```cpp
if(countNonZero(binaria) > (int)(binaria.total()/2)) binaria = 255 - binaria;
```

**Componente con más información** (tras quitar el ruido):

```cpp
medianBlur(color, filtrada, 5);
cvtColor(filtrada, hsv, COLOR_BGR2HSV);
vector<Mat> c; split(filtrada, c);                    // B, G, R
vector<Mat> h; split(hsv, h);                         // H, S, V
for(int k=0;k<3;k++) c.push_back(h[k]);
// meanStdDev de cada uno: el de mayor desviación contiene el número
```

**Guardar un CSV** (como el Ej-1 y el Ej-4): `ofstream f("datos.csv", ios::out); f << a << ";" << b << endl; f.close();`

---

## 6. Formulario matemático

| Concepto | Fórmula |
|---|---|
| Grupo del píxel | $g = j \bmod 2$ (columnas), $i \bmod 2$ (filas), $(i+j) \bmod 2$ (ajedrez) |
| Evidencia del patrón | $P_k = 100\,\frac{\#\text{grises en } k}{\#k}$, $D = \lvert P_0 - P_1 \rvert$; patrón $= \arg\max D$ |
| Por qué el patrón equivocado da 50 % | Cada grupo contiene mitad píxeles de cada imagen oculta |
| Compactar | filas: $(\lfloor i/2 \rfloor, j)$; columnas y ajedrez: $(i, \lfloor j/2 \rfloor)$ |
| Gris por promedio (Ej-2) | $Y = (B + G + R)/3$ |
| Gris ponderado (Ej-2) | $Y = 0.114B + 0.587G + 0.299R$ |
| Media y desviación | $\mu = \frac{1}{n}\sum x$, $\sigma = \sqrt{\frac{1}{n}\sum (x-\mu)^2} = \sqrt{\overline{x^2} - \mu^2}$ |
| Negativo | $s = 255 - r$ |
| Normalización min–max | $s = 255\,\frac{r - r_{\min}}{r_{\max} - r_{\min}}$ |
| Ecualización | $s_k = \operatorname{round}\left(255 \sum_{v \le k} h(v)/n\right)$ (CDF) |
| Convolución (hojas del docente) | $g(i,j) = \operatorname{round}\left(\frac{\sum_m \sum_n k(m,n)\, f(i+m, j+n)}{\sum k}\right)$; ej. $k = [1\ 3\ 1;\ 3\ 7\ 3;\ 1\ 3\ 1]/23$ |
| Gauss | $w(m,n) \propto e^{-(m^2+n^2)/(2\sigma^2)}$, normalizado a suma 1 |
| Media de $n$ píxeles ruidosos | $\sigma_{\text{salida}} \approx \sigma / \sqrt{n}$ |
| Mediana | Valor central de la vecindad ordenada; elimina impulsos si son menos de la mitad |
| Sobel | $G_x = [1\ 0\ {-1};\ 2\ 0\ {-2};\ 1\ 0\ {-1}]$, $G_y = [1\ 2\ 1;\ 0\ 0\ 0;\ {-1}\ {-2}\ {-1}]$; el docente combina $0.5\lvert G_x\rvert + 0.5\lvert G_y\rvert$ |
| HSV (8 bits) | $V = \max$, $S = 255\,(V - \min)/V$, $H = \text{tono}/2 \in [0, 180]$ |
| Otsu | $T^* = \arg\max_T\ \omega_0\,\omega_1\,(\mu_0 - \mu_1)^2$ |
| Sal y pimienta (Ej-9) | Una fracción $p$ de píxeles, elegidos al azar, pasa a 255 (sal) o a 0 (pimienta) |

---

## 7. Qué técnica usar según lo que ves

| Lo que ves (imagen o histograma) | Técnica | Motivo |
|---|---|---|
| El histograma ocupa pocos niveles y el objeto no se ve | `normalize` MINMAX o `equalizeHist` | Estira el contraste |
| La iluminación varía por zonas | CLAHE | Ecualiza por regiones |
| Grano fino; histograma ancho alrededor de una moda | `GaussianBlur` / `blur` | Promediar reduce σ |
| Puntos blancos y negros sueltos; picos en 0 y 255 | `medianBlur` | La mediana ignora los extremos |
| La información está en un color | `split` y/o HSV; comparar σ de cada componente | Aislar el componente que la lleva |
| Histograma con dos modas | Otsu (o umbral en el valle) | Binarizar |
| Texto oscuro sobre fondo claro | Negativo | Dejar el texto blanco |
| Hay que encontrar bordes | Sobel / Canny | Gradiente |
| Puntos o huecos en la binaria | Apertura o cierre (morfología) | Limpiar |
| Dos imágenes intercaladas | Recorrido + módulo + estadística por grupo | Separar con evidencia numérica |

Regla de la rúbrica: elige la combinación más simple que funcione y guarda la imagen o el histograma de cada idea descartada.

---

## 8. Plantilla de bitácora

```text
### Hipótesis N: <enunciado que se pueda comprobar con un número o una imagen>
- Qué observé: <motivación>
- Qué calculé: <función o línea de código; imagen o histograma generado>
- Evidencia: <cifra exacta de la consola> + <archivo .png>
- Resultado: CONFIRMADA / DESCARTADA
- Qué cambia en el algoritmo: <decisión>
```

Mínimo: 2 hipótesis con evidencia propia y al menos 1 descartada.

---

## 9. Errores frecuentes

- Usar `at<uchar>` en una imagen de 3 canales (o `at<Vec3b>` en una gris): valores basura o fallo.
- Confundir el orden: `at(fila, columna)`, pero `Point(x, y)` y `Size(ancho, alto)`.
- Pensar en RGB: OpenCV guarda **BGR** (`[0]` es azul).
- División entera: `100*grises/total` con `int` trunca. Usa `double`.
- Desbordar `uchar` al asignar más de 255. Usa `saturate_cast<uchar>(v)`.
- Dimensiones impares al dividir entre 2: reserva `(n+1)/2`.
- Ejecutar desde la carpeta equivocada: con CMake se ejecuta desde `build/` y las rutas llevan `../`.
- Olvidar `waitKey`: sin esa llamada, `imshow` no dibuja.
- Kernel par en `GaussianBlur` o `medianBlur`: error.
- Otsu sobre una imagen de 3 canales: error (pasa un solo canal).
- Ver imágenes reducidas por vecino más cercano puede inventar patrones. Mira las evidencias a tamaño real.
- En Fish, `$(...)` no existe: usa `(... | string split -n " ")`.

---

## 10. Orden de trabajo en el examen

Los porcentajes son orientativos; ajústalos a la duración real.

1. (5 %) Copiar la plantilla y compilar un programa vacío.
2. (10 %) Cargar las imágenes e imprimir tamaño, canales, tipo, media y σ.
3. (15 %) Probar las hipótesis de patrón: recorrido, `%` y estadística por grupo; imprimir la tabla.
4. (10 %) Separar y guardar las imágenes.
5. (15 %) Palabra: histograma, suavizado y umbral.
6. (15 %) Número: componentes, mediana, σ y umbral.
7. (30 %) Informe: resultados, bitácora con imágenes, fórmulas y declaración de IA. Exportar a PDF (LibreOffice Writer).
