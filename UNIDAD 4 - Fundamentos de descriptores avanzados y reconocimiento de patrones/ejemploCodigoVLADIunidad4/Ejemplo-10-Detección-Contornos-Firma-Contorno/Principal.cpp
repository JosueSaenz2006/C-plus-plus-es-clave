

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

Mat imagen;
Mat lienzo;
Mat imgContornos;

vector<vector<Point> > puntos;
Point centroide;

Moments momentos;


double getDistancia(Point p1, Point p2){
    return sqrt(pow(p1.x-p2.x, 2) + pow(p1.y - p2.y, 2));
}

Mat dibujarFirma(Size tam, vector<Point> puntosContorno, Point centroid){
    Mat imgFirma = Mat::zeros(tam, CV_8UC3);

    vector<double> distancias = vector<double>();
    double d = 0;

    double maxim = 0;



    for (int i=0;i<puntosContorno.size();i++){
        d = getDistancia(puntosContorno[i], centroide);
        distancias.push_back(d);

        if (maxim<d)
            maxim = d;
    }

    double dx = ((double)tam.width)/((double) puntosContorno.size());
    double dy = ((double)tam.height)/maxim;

    for(int i=0;i<distancias.size();i++){
        circle(imgFirma, Point(i*dx,((double)tam.height)-dy*distancias[i]), 2, Scalar(23,23,233),-1);
    }

    return imgFirma;

}

void eventoTrack(int v, void *data){
    int pos = getTrackbarPos("Contornos", "Lienzo");
    if(puntos.size()>0 && pos<puntos.size()){
        Mat binaria;
        imgContornos = Mat(imagen.size(), CV_8UC3, Scalar(177, 177, 177));

        drawContours(imgContornos, puntos, pos, Scalar(233, 23, 23), 1);
        cvtColor(imgContornos, binaria, COLOR_BGR2GRAY);

        momentos = moments(binaria, true);

        putText(imgContornos, "Contornos [" + to_string(pos) +"]", Point(10,40), FONT_HERSHEY_DUPLEX, 1.0, Scalar(233, 233, 33));

        imgContornos.copyTo(lienzo(Rect(imgContornos.cols*2,0,imgContornos.cols,imgContornos.rows)));
        centroide = Point(momentos.m10/momentos.m00, momentos.m01/momentos.m00);

        cout << "Centroide x = " << centroide.x << " Centroide.y = " << centroide.y << endl;

        circle(imgContornos, centroide, 7, Scalar(23,23,233), -1);
        imgContornos.copyTo(lienzo(Rect(imagen.cols*2,0,imagen.cols,imagen.rows)));


        Mat imgFirma = dibujarFirma(imagen.size(), puntos[pos], centroide);
        putText(imgFirma, "Firma", Point(10,70), FONT_HERSHEY_DUPLEX, 1.0, Scalar(233, 233, 33));

        imgFirma.copyTo(lienzo(Rect(0,imgContornos.rows,imgContornos.cols,imgContornos.rows)));

        imshow("Lienzo", lienzo);
    }
}


int main(int argc, char *argv[]){

    imagen = imread("../Triangulo.jpg");
    Mat gris;
    Mat bordes;
    Mat tmp;

    centroide = Point(imagen.cols/2, imagen.rows/2);

    vector<Vec4i> jerarquia;

    namedWindow("Lienzo", WINDOW_AUTOSIZE);
    createTrackbar("Contornos", "Lienzo", nullptr, 10, eventoTrack, NULL);
    setTrackbarPos("Contornos", "Lienzo", 0);

    lienzo = Mat::zeros(Size(imagen.cols*3, imagen.rows*2), CV_8UC3);

    //cvtColor(gradiente, tmp, COLOR_GRAY2BGR);

    cvtColor(imagen, gris, COLOR_BGR2GRAY);

    //Laplacian(gris, Laplaciano, 5);
    Canny(gris, bordes, 120, 120*3, 5);
    //convertScaleAbs(Laplaciano, Laplaciano);

    findContours(bordes, puntos, jerarquia, RETR_TREE, CHAIN_APPROX_NONE);

    imgContornos = Mat(imagen.size(), CV_8UC3, Scalar(177, 177, 177));

    for(int i=0;i<puntos.size();i++){
        cout << "Contorno = " << i << " =» " << puntos[i].size() << endl;
    }

    cvtColor(bordes, tmp, COLOR_GRAY2BGR);
    putText(tmp, "Bordes", Point(10,70), FONT_HERSHEY_DUPLEX, 1.0, Scalar(233, 233, 33));
    tmp.copyTo(lienzo(Rect(imagen.cols,0,imagen.cols,imagen.rows)));

    drawContours(imgContornos, puntos, 0, Scalar(23, 23, 233), 1);

    putText(imgContornos, "Contornos", Point(10,70), FONT_HERSHEY_DUPLEX, 1.0, Scalar(233, 233, 33));
    imgContornos.copyTo(lienzo(Rect(imagen.cols*2,0,imagen.cols,imagen.rows)));

    putText(imagen, "Original", Point(10,70), FONT_HERSHEY_DUPLEX, 1.0, Scalar(233, 233, 33));
    imagen.copyTo(lienzo(Rect(0,0,imagen.cols,imagen.rows)));
    
    imshow("Lienzo", lienzo);

    waitKey(0);

    destroyAllWindows();
    

    return 0;
}