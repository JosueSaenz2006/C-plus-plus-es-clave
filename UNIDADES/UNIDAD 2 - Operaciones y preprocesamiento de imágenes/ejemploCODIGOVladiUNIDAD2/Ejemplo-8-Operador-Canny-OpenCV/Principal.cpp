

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

Mat element;


void eventoTrack(int v, void *data){

    element = getStructuringElement(MORPH_CROSS, Size(v,v), Point(-1,-1));
}


int main(int argc, char *argv[]){

    VideoCapture video(0);
    
    if(video.isOpened()){
        //namedWindow("Video", WINDOW_AUTOSIZE);
        //namedWindow("Gris", WINDOW_AUTOSIZE);
        //namedWindow("Media", WINDOW_AUTOSIZE);
        namedWindow("Lienzo", WINDOW_AUTOSIZE);

        createTrackbar("Kernel", "Lienzo", nullptr, 255, eventoTrack, NULL);
        setTrackbarPos("Kernel", "Lienzo", 3);

        createTrackbar("Kernel-Canny", "Lienzo", nullptr, 400, eventoTrack, NULL);
        setTrackbarPos("Kernel-Canny", "Lienzo", 130);


        Mat frame;
        Mat gris;
        Mat imgGauss;
        Mat gX;
        Mat gY;
        Mat gXPos;
        Mat gYPos;
        Mat gradiente;
        Mat tmp;
        Mat lienzo;
        Mat laplaciano;
        Mat laplacianoAbs;
        Mat operacion;
        Mat canny;
        double lowThreshold = 50.0;


        int tam = getTrackbarPos("Kernel", "Lienzo");
        element = getStructuringElement(MORPH_CROSS, Size(tam,tam), Point(-1,-1));

        while(3==3){
            video >> frame;
            resize(frame, frame, Size(), 0.7, 0.7);
            cvtColor(frame, gris, COLOR_BGR2GRAY);

            if(lienzo.empty()){
                lienzo = Mat::zeros(Size(frame.cols*4, frame.rows*2), CV_8UC3);
            }

            frame.copyTo(lienzo(Rect(0,0,frame.cols,frame.rows)));
            cvtColor(gris, tmp, COLOR_GRAY2BGR);

            tmp.copyTo(lienzo(Rect(frame.cols,0,frame.cols,frame.rows)));

            GaussianBlur(gris, imgGauss, Size(5,5), 1.73, 1.73);

            Sobel(imgGauss, gX, CV_16S, 1, 0, 3, 1, 0);
            Sobel(imgGauss, gY, CV_16S, 0, 1, 3, 1, 0);

            cvtColor(imgGauss, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(frame.cols*2,0,frame.cols,frame.rows)));

            convertScaleAbs(gX, gXPos);
            convertScaleAbs(gY, gYPos);

            cvtColor(gXPos, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(0,frame.rows,frame.cols,frame.rows)));

            cvtColor(gYPos, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(frame.cols,frame.rows,frame.cols,frame.rows)));

            addWeighted(gXPos, 0.5, gYPos, 0.5, 0, gradiente);

            cvtColor(gradiente, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(frame.cols*2,frame.rows,frame.cols,frame.rows)));

            Laplacian(imgGauss, laplaciano, CV_16S, 5, 1, 0);

            convertScaleAbs(laplaciano, laplacianoAbs);
            cvtColor(laplacianoAbs, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(frame.cols*3,0,frame.cols,frame.rows)));

            // Operador de Canny
            Canny(gris, canny, lowThreshold, 
            lowThreshold*((double)getTrackbarPos("Kernel-Canny","Lienzo"))/100.0, 3, 0);


            morphologyEx(laplacianoAbs, operacion, MORPH_ERODE, element, Point(-1,-1), 1);
            
            cvtColor(canny, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(frame.cols*3,frame.rows,frame.cols,frame.rows)));

            imshow("Lienzo", lienzo);

            if(waitKey(23)==27)
                break;
        }

        video.release();
        destroyAllWindows();
    }

    return 0;
}