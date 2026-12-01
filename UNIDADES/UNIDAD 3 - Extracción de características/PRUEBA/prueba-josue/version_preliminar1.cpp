#include <opencv2/opencv.hpp>
#include <iostream>
#include <bitset>
#include <cmath>
using namespace std;
using namespace cv;

int main(int argc, char** argv) {
    Mat imagen = imread(argc > 1 ? argv[1] :
        "ARCHIVOS/Saenz_Arias_Josue_Gabriel/Saenz_Arias_Josue_Gabriel_A.png");
    if (imagen.empty()) return 1;

    vector<Mat> canales;
    split(imagen, canales);
    int histo[3][256] = {};
    int i, j, c, v, k, a, b, maximo;
    Vec3b pixel;
    double suma;
    Mat lienzo, prueba, anterior, mediana, restaurada;
    cout << "Dimensiones: " << imagen.cols << " x " << imagen.rows << endl;

    // Evidencia inicial: histograma de cada canal.
    for (i = 0; i < imagen.rows; i++)
        for (j = 0; j < imagen.cols; j++) {
            pixel = imagen.at<Vec3b>(i,j);
            for (c = 0; c < 3; c++) histo[c][pixel[c]]++;
        }
    for (c = 0; c < 3; c++) {
        a = 0; b = 255; maximo = 0;
        while (histo[c][a] == 0) a++;
        while (histo[c][b] == 0) b--;
        for (v = 0; v < 256; v++)
            if (histo[c][v] > maximo) maximo = histo[c][v];
        cout << "Canal " << c << ": [" << a << "," << b
             << "]  H(0)=" << histo[c][0] << " H(255)=" << histo[c][255] << endl;
        lienzo = Mat(260, 512, CV_8UC1, Scalar(255));
        for (v = 0; v < 256; v++)
            line(lienzo, Point(2*v,259),
                 Point(2*v,259-cvRound(250.0*histo[c][v]/maximo)), Scalar(0), 2);
        imwrite("histograma_" + to_string(c) + ".png", lienzo);
        imwrite("canal_" + to_string(c) + ".png", canales[c]);
    }

    // Hipotesis: probar las siete rotaciones inversas del canal 1.
    Mat azul(imagen.size(), CV_8UC1);
    for (k = 0; k <= 7; k++) {
        prueba = Mat(imagen.size(), CV_8UC1);
        for (i = 0; i < imagen.rows; i++)
            for (j = 0; j < imagen.cols; j++) {
                v = canales[1].at<uchar>(i,j);
                prueba.at<uchar>(i,j) = (k == 0) ? v :
                    ((v >> k) | (v << (8-k))) & 255;
            }
        suma = 0;
        for (i = 0; i < imagen.rows; i++)
            for (j = 0; j < imagen.cols; j++) {
                v = prueba.at<uchar>(i,j);
                if (i > 0) suma += abs(v-prueba.at<uchar>(i-1,j));
                if (j > 0) suma += abs(v-prueba.at<uchar>(i,j-1));
            }
        cout << "Rotacion derecha k=" << k << ": diferencia media="
             << suma / (imagen.rows*(imagen.cols-1)+imagen.cols*(imagen.rows-1)) << endl;
        if (k == 4 || k == 5) imwrite("rotacion_" + to_string(k) + ".png", prueba);
        if (k == 5) azul = prueba.clone();
    }

    // Canal 0: deshacer negativo y corregir solo los extremos impulsivos.
    Mat rojo = 255 - canales[0];
    medianBlur(rojo, mediana, 3);
    for (i = 0; i < imagen.rows; i++)
        for (j = 0; j < imagen.cols; j++) {
            v = canales[0].at<uchar>(i,j);
            if (v == 0 || v == 255)
                rojo.at<uchar>(i,j) = mediana.at<uchar>(i,j);
        }

    // Canal 2: expansion del rango observado, con redondeo y saturacion.
    Mat verde(imagen.size(), CV_8UC1);
    a = 0; b = 255;
    while (histo[2][a] == 0) a++;
    while (histo[2][b] == 0) b--;
    if (a == b) return 2;
    for (i = 0; i < imagen.rows; i++)
        for (j = 0; j < imagen.cols; j++) {
            v = canales[2].at<uchar>(i,j);
            verde.at<uchar>(i,j) = saturate_cast<uchar>(255.0*(v-a)/(b-a));
        }

    // Reordenar: OpenCV espera B, G, R.
    merge(vector<Mat>{rojo, azul, verde}, prueba);
    imwrite("hipotesis_orden_012.png", prueba);
    merge(vector<Mat>{azul, verde, rojo}, restaurada);
    imwrite("restaurada.png", restaurada);
    imwrite("rojo_corregido.png", rojo);
    imwrite("verde_expandido.png", verde);

    pixel = restaurada.at<Vec3b>(52,51);
    cout << "Defensa 1 BGR (51,52): " << pixel << endl;
    pixel = imagen.at<Vec3b>(118,160);
    cout << "Defensa 2 canales (160,118): " << pixel << endl;
    for (c = 0; c < 3; c++)
        cout << "Canal " << c << ": " << bitset<8>(pixel[c]) << endl;
    cout << "Defensa 2 restaurado BGR: " << restaurada.at<Vec3b>(118,160) << endl;
    if (argc > 2 && string(argv[2]) == "--mostrar") {
        imshow("Alterada", imagen);
        imshow("Restaurada", restaurada);
        waitKey(0);
    }
    return 0;
}
