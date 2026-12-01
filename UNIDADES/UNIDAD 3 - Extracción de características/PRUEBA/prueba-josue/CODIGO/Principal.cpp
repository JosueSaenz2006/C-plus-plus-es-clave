// Evaluación práctica U1-U2, Fila A: «Los canales alterados»
// Deshace la operación de cada canal (inversión, rotación de bits, compresión) y los reordena a B, G, R.
// Compilar: make      Ejecutar: make run
// Codigo desarrollado por Josué Saenz Arias, 2026-12-01, para la prueba de la UNIDAD 2 FILA A.
// Me ayude de Claude Code y lo justifico dentro del informe.

#include <iostream> // Entrada y salida por consola (cout)
#include <cmath> // Operaciones matemáticas (round, abs)
#include <opencv2/core/core.hpp> // Mat, Vec3b, uchar
#include <opencv2/highgui/highgui.hpp> // imshow, waitKey
#include <opencv2/imgproc/imgproc.hpp> // medianBlur, line, putText
#include <opencv2/imgcodecs/imgcodecs.hpp> // imread, imwrite

using namespace std;
using namespace cv;

int main(int argc, char *argv[])
{
    Mat imagen = imread(argc>1 ? argv[1] : "ARCHIVOS/Saenz_Arias_Josue_Gabriel/Saenz_Arias_Josue_Gabriel_A.png");
    if(imagen.empty())
    {
        cout << "No se pudo leer la imagen" << endl;
        return -1;
    }

    Vec3b pixel;
    int histo[3][256] = {0}, minimo[3], maximo[3], mayor = 0, valor = 0, mejorK = 0, rojo = 0, verde = 0, azul = 0;
    int orden[6][3] = {{0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}};
    double suma = 0, menor = -1;
    Mat ruidoso(imagen.size(), CV_8UC1), mediana, grafico, rotada(imagen.size(), CV_8UC1);
    Mat deshecha(imagen.size(), CV_8UC3), restaurada(imagen.size(), CV_8UC3), prueba(imagen.size(), CV_8UC3);
    Mat lienzoRotaciones = Mat::zeros(Size(imagen.cols*4, imagen.rows*2), CV_8UC1);
    Mat lienzoOrdenes = Mat::zeros(Size(imagen.cols*3, imagen.rows*2), CV_8UC3);

    // 1) Histograma de cada canal guardado, contando píxeles (Ej-4, l.51-57 y 70-74), y copia del canal 0 (el del ruido)
    for(int i=0;i<imagen.rows;i++)
    {
        for(int j=0;j<imagen.cols;j++)
        {
            pixel = imagen.at<Vec3b>(i,j);
            for(int c=0;c<3;c++)
                histo[c][pixel[c]]++;
            ruidoso.at<uchar>(i,j) = pixel[0];
        }
    }
    for(int c=0;c<3;c++)
    {
        minimo[c] = 0;
        maximo[c] = 255;
        while(histo[c][minimo[c]]==0) minimo[c]++;    // primer nivel con píxeles
        while(histo[c][maximo[c]]==0) maximo[c]--;    // último nivel con píxeles
        mayor = 0;
        for(int v=0;v<256;v++)
            if(histo[c][v]>mayor) mayor = histo[c][v];
        grafico = Mat::zeros(Size(1024, 400), CV_8UC3);
        for(int v=0;v<256;v++)
            line(grafico, Point(4*v, 400), Point(4*v, 400 - 400*histo[c][v]/mayor), Scalar(3,3,233), 2);
        imwrite("histograma_" + to_string(c) + ".png", grafico);
        cout << "Canal " << c << ": rango [" << minimo[c] << ", " << maximo[c] << "]  H(0) = " << histo[c][0] << "  H(255) = " << histo[c][255] << endl;
    }
    if(maximo[2]==minimo[2]) return -1;               // sin rango no se puede expandir el canal 2

    // 2) Canal 1: probar las 8 rotaciones inversas (k bits a la derecha) recorriendo píxeles;
    //    la correcta es la imagen más continua: menor diferencia media entre vecinos horizontales
    for(int k=0;k<8;k++)
    {
        suma = 0;
        for(int i=0;i<imagen.rows;i++)
        {
            for(int j=0;j<imagen.cols;j++)
            {
                valor = imagen.at<Vec3b>(i,j)[1];
                rotada.at<uchar>(i,j) = ((valor >> k) | (valor << (8-k))) & 255;
                if(j>0)
                    suma += abs(rotada.at<uchar>(i,j) - rotada.at<uchar>(i,j-1));
            }
        }
        suma = suma/(imagen.rows*(imagen.cols-1));
        cout << "Rotacion inversa k = " << k << ": diferencia media entre vecinos = " << suma << endl;
        if(menor<0 || suma<menor)
        {
            menor = suma;
            mejorK = k;
        }
        putText(rotada, "k = " + to_string(k), Point(10,40), FONT_HERSHEY_SIMPLEX, 1.2, Scalar(255), 3);
        rotada.copyTo(lienzoRotaciones(Rect((k%4)*imagen.cols, (k/4)*imagen.rows, imagen.cols, imagen.rows)));
    }
    cout << "  => canal 1: se deshace rotando " << mejorK << " bits a la derecha" << endl;

    // 3) Canal 0: mediana 3x3 (Ej-9, l.133), que solo se usará donde hay un impulso (0 o 255)
    medianBlur(ruidoso, mediana, 3);

    // 4) Deshacer cada canal recorriendo píxeles y armar el orden B, G, R (Ej-3, l.97)
    for(int i=0;i<imagen.rows;i++)
    {
        for(int j=0;j<imagen.cols;j++)
        {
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

    // 5) Orden: las 6 permutaciones en un lienzo (Ej-9, l.121-128); solo BGR = (1,2,0) da colores naturales
    for(int p=0;p<6;p++)
    {
        for(int i=0;i<imagen.rows;i++)
        {
            for(int j=0;j<imagen.cols;j++)
            {
                pixel = deshecha.at<Vec3b>(i,j);
                prueba.at<Vec3b>(i,j) = Vec3b(pixel[orden[p][0]], pixel[orden[p][1]], pixel[orden[p][2]]);
            }
        }
        putText(prueba, "BGR = (" + to_string(orden[p][0]) + "," + to_string(orden[p][1]) + "," + to_string(orden[p][2]) + ")",
                Point(10,40), FONT_HERSHEY_SIMPLEX, 1.2, Scalar(255,255,255), 3);
        prueba.copyTo(lienzoOrdenes(Rect((p%3)*imagen.cols, (p/3)*imagen.rows, imagen.cols, imagen.rows)));
    }

    // 6) Defensa escrita: at(fila, columna), así que x es la columna y y es la fila
    cout << "Defensa 1: restaurada en x=51, y=52 -> BGR = " << restaurada.at<Vec3b>(52,51) << endl;
    pixel = imagen.at<Vec3b>(118,160);
    cout << "Defensa 2: alterada en x=160, y=118" << endl;
    for(int c=0;c<3;c++)
    {
        cout << "  canal " << c << " = " << (int)pixel[c] << " = ";
        for(int bit=7;bit>=0;bit--)
            cout << ((pixel[c] >> bit) & 1);
        cout << endl;
    }
    cout << "  restaurada en x=160, y=118 -> BGR = " << restaurada.at<Vec3b>(118,160) << endl;

    imwrite("restaurada.png", restaurada);
    imwrite("rotaciones.png", lienzoRotaciones);
    imwrite("ordenes.png", lienzoOrdenes);
    imshow("Alterada", imagen);
    imshow("Restaurada", restaurada);
    waitKey(0);
    return 0;
}
