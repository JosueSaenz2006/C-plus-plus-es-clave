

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


double momentosBase[] = {5.10280056338028,10.4993767605634,1554.86342253521,1501.61157746479,2544396.74647887,4914.12971830986,-71498.385915493};

void eventoTrack(int v, void *data){
    cout << "Evento Track: " << v << endl;   
}

double distancia(double momentosHU[7]){
    double dis = 0;

    for(int i=0;i<7;i++){
        dis+=pow(momentosHU[i]-momentosBase[i],2);
    }

    return sqrt(dis);
}


int main(int argc, char *argv[]){

    // Captura de vídeo y conversión del espacio de color
    VideoCapture video(0);

    if(video.isOpened()){
        Mat frame;
        Mat hsv;
        Mat lab;
        Mat binaria;
        Mat negativo;

        Moments momentos;

        namedWindow("Video", WINDOW_AUTOSIZE);
        namedWindow("HSV", WINDOW_AUTOSIZE);
        namedWindow("Lab", WINDOW_AUTOSIZE);
        namedWindow("Binaria", WINDOW_AUTOSIZE);

        createTrackbar("HMin","Video",nullptr,180,eventoTrack,NULL);
        createTrackbar("SMin","Video",nullptr,255,eventoTrack,NULL);
        createTrackbar("VMin","Video",nullptr,255,eventoTrack,NULL);

        createTrackbar("HMax","Video",nullptr,180,eventoTrack,NULL);
        createTrackbar("SMax","Video",nullptr,255,eventoTrack,NULL);
        createTrackbar("VMax","Video",nullptr,255,eventoTrack,NULL);

        setTrackbarPos("HMin", "Video", 173);
        setTrackbarPos("SMin", "Video", 75);
        setTrackbarPos("VMin", "Video", 101);

        setTrackbarPos("HMax", "Video", 180);
        setTrackbarPos("SMax", "Video", 193);
        setTrackbarPos("VMax", "Video", 218);

        int pixel = 0;
        Vec3b pixelColor, pixelNegativo;
        int promedio = 0;
        Point centroide;
        double momentosHU[7];
        double dis = 0;

        while(3==3){
            video >> frame;

            flip(frame, frame, 1);
            cvtColor(frame, hsv, COLOR_BGR2HSV);
            cvtColor(frame, lab, COLOR_BGR2Lab);

            inRange(hsv, Scalar(
                getTrackbarPos("HMin","Video"), 
                getTrackbarPos("SMin","Video"), 
                getTrackbarPos("VMin","Video")), 
                Scalar(
                    getTrackbarPos("HMax","Video"), 
                    getTrackbarPos("SMax","Video"), 
                    getTrackbarPos("VMax","Video")), 
                binaria);

            momentos = moments(binaria, true);

            centroide = Point(momentos.m10/momentos.m00, momentos.m01/momentos.m00);

            if (momentos.m00>=300){
                circle(frame, centroide, 23, Scalar(23,23,233), -1);
                HuMoments(momentos, momentosHU);
                /*
                for(int i=0;i<7;i++){
                    cout << momentosHU[i] << ";";
                }
                cout << endl;
                */

                dis = distancia(momentosHU);
                cout << "distancia: " << dis << endl;

                if (dis<3.54243e+06){
                    putText(frame, "Cara", centroide, FONT_HERSHEY_SIMPLEX, 1.0, Scalar(233, 23, 23));
                }
            }

            //cout << "área: " << momentos.m00 << endl;

            imshow("Video", frame);
            imshow("HSV", hsv);
            imshow("Lab", lab);
            imshow("Binaria", binaria);

            if(waitKey(23)==27){
                break;
            }
        }
        video.release();
        destroyAllWindows();
    }

    return 0;
}