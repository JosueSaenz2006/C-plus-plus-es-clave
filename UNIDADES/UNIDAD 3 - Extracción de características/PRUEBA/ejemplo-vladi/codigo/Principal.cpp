// =====================================================================================
// Evaluación Práctica UNIDAD 2 - Dos imágenes intercaladas píxel a píxel
// Misma estructura que los ejemplos del docente: Principal.cpp + CMakeLists.txt -> vision.bin
//
// Compilar:  mkdir build && cd build && cmake .. && make
// Ejecutar (desde build/):
//     ./vision.bin                        -> procesa ../../archivos/practica/practica_1..3.png
//     ./vision.bin ruta1.png ruta2.png    -> cualquier otra imagen, sin modificar el código
// Resultados: ../resultados/<nombre>/ (imágenes intermedias, histogramas y lienzo)
// =====================================================================================

#include <iostream> // Librería con funciones de entrada y salida de datos por consola
#include <cstring> // Manejo de cadenas de texto
#include <cmath> // Operaciones matemáticas
#include <cstdlib> // Librería de funciones estándar de C++

#include <vector> // Listas dinámicas
#include <random> // Generación y manejo de números pseudo-aleatorios

#include <filesystem>  // Funciones para acceso a directorios
#include <sstream> // Funciones para lectura de datastreams, conversiones de tipo de datos, etc.
#include <fstream> // Funciones para crear archivos de texto y leer archivos

// Librerías de OpenCV
#include <opencv2/core/core.hpp> // Contiene las funciones básicas para representar imágenes (estructuras de matrices y arreglos, etc.)
#include <opencv2/highgui/highgui.hpp> // Contiene las funciones básicas para crear GUI (interfaz gráfica de usuario)
#include <opencv2/imgproc/imgproc.hpp> // Contiene funciones para procesamiento de imágenes
#include <opencv2/imgcodecs/imgcodecs.hpp> // Contiene los enlaces para carga y manipulación de imágenes en diferentes formatos
#include <opencv2/video/video.hpp> // Librería para visualizción de vídeo y streaming
#include <opencv2/videoio/videoio.hpp> // Librería para lectura/escritura de vídeo y streaming

using namespace std;
using namespace cv;

string nombrePatron[] = {"columnas j%2", "filas i%2", "ajedrez (i+j)%2"};
string nombreComponente[] = {"B", "G", "R", "H", "S", "V"};

// Grupo (0 o 1) del píxel de la fila i y la columna j: el módulo % 2 alterna 0,1,0,1...
int grupo(int i, int j, int patron){
    if(patron==0)
        return j%2;
    if(patron==1)
        return i%2;
    return (i+j)%2;
}

// Evidencia numérica del patrón: porcentaje de píxeles grises (B=G=R) en cada grupo.
// Patrón correcto: un grupo ~100 % gris (palabra) y el otro ~0 % (número a color) -> D ~ 100.
// Patrón incorrecto: cada grupo mezcla mitad y mitad de las dos imágenes -> ~50 % y ~50 % -> D ~ 0.
int detectarPatron(Mat imagen, int &grupoGris){
    Vec3b pixelColor;
    int mejor = 0;
    double mejorD = -1;

    for(int p=0;p<3;p++){
        double total[2] = {0, 0};
        double grises[2] = {0, 0};
        double suma[2] = {0, 0};

        for(int i=0;i<imagen.rows;i++){
            for(int j=0;j<imagen.cols;j++){
                pixelColor = imagen.at<Vec3b>(i,j);
                int g = grupo(i, j, p);

                total[g]++;
                suma[g] += (pixelColor[0]+pixelColor[1]+pixelColor[2])/3.0;

                if(pixelColor[0]==pixelColor[1] && pixelColor[1]==pixelColor[2])
                    grises[g]++;
            }
        }

        double p0 = 100.0*grises[0]/total[0];
        double p1 = 100.0*grises[1]/total[1];
        double d = fabs(p0-p1);

        cout << "  H" << p+1 << " " << nombrePatron[p] << ": grises g0=" << p0 << "% g1=" << p1 << "% D=" << d
             << " | media g0=" << suma[0]/total[0] << " g1=" << suma[1]/total[1] << endl;

        if(d>mejorD){
            mejorD = d;
            mejor = p;
            grupoGris = (p0>=p1) ? 0 : 1;
        }
    }

    // shortcut: supone que una de las dos imágenes es gris; si ninguna lo fuera, decidir por |media g0 - media g1|.
    if(mejorD<50)
        cout << "  AVISO: evidencia debil (D < 50), revisar las medias de los grupos" << endl;

    return mejor;
}

// Separa las dos imágenes recorriendo los píxeles: el grupo gris va a "palabra" (1 canal) y el otro a "numero" (3 canales).
// Compactación: filas -> (i/2, j); columnas y ajedrez -> (i, j/2), porque cada fila conserva la mitad de sus píxeles.
void separar(Mat imagen, int patron, int grupoGris, Mat &palabra, Mat &numero){
    int filas = (patron==1) ? (imagen.rows+1)/2 : imagen.rows;
    int columnas = (patron==1) ? imagen.cols : (imagen.cols+1)/2; // +1: también sirve con dimensiones impares

    palabra = Mat::zeros(Size(columnas, filas), CV_8UC1);
    numero = Mat::zeros(Size(columnas, filas), CV_8UC3);

    for(int i=0;i<imagen.rows;i++){
        for(int j=0;j<imagen.cols;j++){
            int fila = (patron==1) ? i/2 : i;
            int columna = (patron==1) ? j : j/2;

            if(grupo(i, j, patron)==grupoGris)
                palabra.at<uchar>(fila, columna) = imagen.at<Vec3b>(i,j)[0]; // B=G=R: basta un canal
            else
                numero.at<Vec3b>(fila, columna) = imagen.at<Vec3b>(i,j);
        }
    }
}

// Umbral de Otsu. Si el blanco ocupa más de la mitad, se aplica el negativo (255 - r):
// el texto ocupa menos área que el fondo, así siempre queda blanco sobre negro.
double binarizar(Mat entrada, Mat &binaria){
    double umbral = threshold(entrada, binaria, 0, 255, THRESH_BINARY | THRESH_OTSU);

    if(countNonZero(binaria) > (int)(binaria.total()/2))
        binaria = 255 - binaria;

    return umbral;
}

// Los 6 componentes de color: B, G, R (espacio BGR) y H, S, V (espacio HSV, como en el Ejemplo-3)
vector<Mat> componentes(Mat color){
    Mat hsv;
    vector<Mat> bgr, canalesHSV;

    cvtColor(color, hsv, COLOR_BGR2HSV);
    split(color, bgr);
    split(hsv, canalesHSV);

    for(int c=0;c<3;c++)
        bgr.push_back(canalesHSV[c]);

    return bgr;
}

// Histograma como en el Ejemplo-4: cuántos píxeles hay de cada nivel 0..255.
// Solo se dibuja el rango de niveles presentes [nivelMin, nivelMax] para que se vean diferencias de 2 o 3 niveles.
// El umbral (si es >= 0) se dibuja en verde entre T y T+1 (THRESH_BINARY pone en blanco los niveles > T).
// Se imprimen los niveles no vacíos como evidencia para la bitácora.
Mat dibujarHistograma(Mat gris, string titulo, double umbral){
    int *histo = new int[256];

    for(int i=0;i<256;i++){
        histo[i] = 0;
    }

    for(int i=0;i<gris.rows;i++){
        for(int j=0;j<gris.cols;j++){
            histo[gris.at<uchar>(i,j)]++;
        }
    }

    int nivelMin = 255, nivelMax = 0;
    double maximo = 0;

    cout << "  " << titulo << " (nivel:cuenta):";
    for(int i=0;i<256;i++){
        if(histo[i]>0){
            cout << " " << i << ":" << histo[i];
            if(i<nivelMin)
                nivelMin = i;
            nivelMax = i;
        }
        if(histo[i]>maximo)
            maximo = histo[i];
    }
    cout << endl;

    Mat lienzo = Mat::zeros(Size(1024, 768), CV_8UC3);
    double ancho = 1024.0/(nivelMax-nivelMin+1); // píxeles por nivel
    double valor = 0.0;

    for(int j=nivelMin;j<=nivelMax;j++){
        valor = (((double)histo[j])*700.0)/maximo;
        rectangle(lienzo, Point((j-nivelMin)*ancho, 768), Point((j-nivelMin+1)*ancho-1, 768-valor), Scalar(3,3,233), -1);
    }

    if(umbral>=0){
        line(lienzo, Point((umbral+1-nivelMin)*ancho, 0), Point((umbral+1-nivelMin)*ancho, 768), Scalar(3,233,3), 2);
        titulo += " | T=" + to_string((int)umbral);
    }

    putText(lienzo, titulo + " | niveles " + to_string(nivelMin) + " a " + to_string(nivelMax), Point(20, 40), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(3,233,233));

    delete [] histo;

    return lienzo;
}

void procesar(string ruta){
    Mat imagen = imread(ruta); // Sin bandera se carga a color (3 canales BGR)

    if(imagen.empty()){
        cout << "No se pudo leer: " << ruta << endl;
        return;
    }

    string nombre = filesystem::path(ruta).stem().string();
    string carpeta = "../resultados/" + nombre + "/";
    filesystem::create_directories(carpeta);

    Scalar media, desv;
    meanStdDev(imagen, media, desv);

    cout << endl << "===== " << nombre << ": " << imagen.cols << "x" << imagen.rows << " canales=" << imagen.channels()
         << " tipo=" << typeToString(imagen.type()) << endl;
    cout << "  media B,G,R = " << media[0] << ", " << media[1] << ", " << media[2]
         << " | desv B,G,R = " << desv[0] << ", " << desv[1] << ", " << desv[2] << endl;

    // 1) Patrón de intercalado
    cout << "Hipotesis de intercalado:" << endl;
    int grupoGris = 0;
    int patron = detectarPatron(imagen, grupoGris);
    cout << "  => Patron elegido: " << nombrePatron[patron] << " | grupo gris = " << grupoGris << endl;

    // Evidencia visual de las 3 hipótesis: solo la correcta da una imagen limpia
    Mat palabra, numero, tmp;
    for(int p=0;p<3;p++){
        separar(imagen, p, grupoGris, palabra, numero);
        normalize(palabra, tmp, 0, 255, NORM_MINMAX);
        imwrite(carpeta + "hipotesis_" + to_string(p+1) + ".png", tmp);
    }

    // 2) Separación con el patrón elegido
    separar(imagen, patron, grupoGris, palabra, numero);
    imwrite(carpeta + "palabra_separada.png", palabra);
    imwrite(carpeta + "numero_separado.png", numero);
    cout << "  Imagenes separadas: " << palabra.cols << "x" << palabra.rows << endl;

    // 3) Palabra: contraste de pocos niveles + ruido gaussiano -> suavizado gaussiano y umbral de Otsu
    cout << "Palabra:" << endl;
    Mat palabraEcualizada, palabraSuave, palabraBinaria;

    equalizeHist(palabra, palabraEcualizada); // la hace visible al ojo, pero con grano
    binarizar(palabra, tmp);                  // hipótesis descartada: umbral sin suavizar
    imwrite(carpeta + "palabra_sin_suavizar.png", tmp);

    GaussianBlur(palabra, palabraSuave, Size(5,5), 1.73, 1.73);
    double umbralPalabra = binarizar(palabraSuave, palabraBinaria);

    imwrite(carpeta + "palabra_ecualizada.png", palabraEcualizada);
    imwrite(carpeta + "palabra.png", palabraBinaria);
    imwrite(carpeta + "histograma_palabra.png", dibujarHistograma(palabra, "palabra separada", -1));
    imwrite(carpeta + "histograma_palabra_suave.png", dibujarHistograma(palabraSuave, "palabra con Gauss 5x5", umbralPalabra));
    cout << "  Umbral de Otsu = " << umbralPalabra << endl;

    // 4) Número: ruido impulsivo -> mediana 5x5 (Ejemplo-9); luego el componente con mayor desviación
    cout << "Numero (desviacion de cada componente: sin filtrar -> con mediana 5x5):" << endl;
    Mat numeroFiltrado, numeroBinario;
    medianBlur(numero, numeroFiltrado, 5);

    vector<Mat> sinFiltro = componentes(numero);
    vector<Mat> conMediana = componentes(numeroFiltrado);

    int elegido = 0;
    double maxDesv = -1;

    for(int c=0;c<6;c++){
        Scalar m1, d1, m2, d2;
        meanStdDev(sinFiltro[c], m1, d1);
        meanStdDev(conMediana[c], m2, d2);
        cout << "  " << nombreComponente[c] << ": " << d1[0] << " -> " << d2[0] << endl;
        imwrite(carpeta + "histograma_" + nombreComponente[c] + ".png",
                dibujarHistograma(conMediana[c], "    " + nombreComponente[c] + " con mediana", -1));

        if(d2[0]>maxDesv){
            maxDesv = d2[0];
            elegido = c;
        }

        normalize(conMediana[c], tmp, 0, 255, NORM_MINMAX);
        imwrite(carpeta + "componente_" + nombreComponente[c] + ".png", tmp);
    }

    cout << "  => Componente elegido (mayor desviacion tras la mediana): " << nombreComponente[elegido] << endl;

    double umbralNumero = binarizar(conMediana[elegido], numeroBinario);
    binarizar(sinFiltro[elegido], tmp); // hipótesis descartada: umbral sin mediana
    imwrite(carpeta + "numero_sin_mediana.png", tmp);
    imwrite(carpeta + "numero.png", numeroBinario);
    imwrite(carpeta + "histograma_numero.png", dibujarHistograma(sinFiltro[elegido], "componente " + nombreComponente[elegido] + " sin filtrar", -1));
    imwrite(carpeta + "histograma_numero_mediana.png", dibujarHistograma(conMediana[elegido], "componente " + nombreComponente[elegido] + " con mediana 5x5", umbralNumero));
    cout << "  Umbral de Otsu = " << umbralNumero << endl;

    // 5) Lienzo 2x2 como en los ejemplos del docente: palabra ecualizada | palabra ; componente | número
    int w = palabra.cols, h = palabra.rows;
    Mat lienzo = Mat::zeros(Size(w*2, h*2), CV_8UC3);

    cvtColor(palabraEcualizada, tmp, COLOR_GRAY2BGR);
    tmp.copyTo(lienzo(Rect(0, 0, w, h)));
    cvtColor(palabraBinaria, tmp, COLOR_GRAY2BGR);
    tmp.copyTo(lienzo(Rect(w, 0, w, h)));
    normalize(conMediana[elegido], tmp, 0, 255, NORM_MINMAX);
    cvtColor(tmp, tmp, COLOR_GRAY2BGR);
    tmp.copyTo(lienzo(Rect(0, h, w, h)));
    cvtColor(numeroBinario, tmp, COLOR_GRAY2BGR);
    tmp.copyTo(lienzo(Rect(w, h, w, h)));

    putText(lienzo, "Ecualizada", Point(5, 15), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(23, 23, 233));
    putText(lienzo, "Gauss 5x5 + Otsu", Point(w+5, 15), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(23, 23, 233));
    putText(lienzo, "Mediana 5x5 -> " + nombreComponente[elegido], Point(5, h+15), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(23, 23, 233));
    putText(lienzo, "Otsu", Point(w+5, h+15), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(23, 23, 233));
    imwrite(carpeta + "lienzo.png", lienzo);

    namedWindow("Original " + nombre, WINDOW_AUTOSIZE);
    namedWindow("Lienzo " + nombre, WINDOW_AUTOSIZE);
    imshow("Original " + nombre, imagen);
    imshow("Lienzo " + nombre, lienzo);
}

int main(int argc, char *argv[]){
    cout << fixed;
    cout.precision(2);

    vector<string> rutas;
    for(int k=1;k<argc;k++)
        rutas.push_back(argv[k]);

    if(rutas.empty()){ // Sin argumentos: los 3 archivos de la práctica (se ejecuta desde build/, como el docente)
        for(int k=1;k<=3;k++)
            rutas.push_back("../../archivos/practica/practica_" + to_string(k) + ".png");
    }

    for(int k=0;k<(int)rutas.size();k++)
        procesar(rutas[k]);

    waitKey(0);
    destroyAllWindows();

    return 0;
}
