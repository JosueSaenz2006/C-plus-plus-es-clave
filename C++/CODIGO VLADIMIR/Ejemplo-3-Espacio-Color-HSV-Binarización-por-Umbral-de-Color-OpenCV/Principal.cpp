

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

void eventoTrack(int v, void *data){
    cout << "Evento Track: " << v << endl;   
}


int main(int argc, char *argv[]){

    // Captura de vídeo y conversión del espacio de color
    // Sin argumento usa la webcam; con argumento abre un archivo de video: ./vision.bin video.mp4
    VideoCapture video = argc > 1 ? VideoCapture(argv[1]) : VideoCapture(0);
    if(!video.isOpened()) cerr << "No se pudo abrir la camara ni el video. Uso: ./vision.bin [video.mp4]" << endl;

    if(video.isOpened()){
        Mat frame;
        Mat hsv;
        Mat lab;
        Mat binaria;
        Mat negativo;

        namedWindow("Video", WINDOW_FREERATIO);
        namedWindow("HSV", WINDOW_FREERATIO);
        namedWindow("Lab", WINDOW_FREERATIO);
        namedWindow("Binaria", WINDOW_FREERATIO);
        namedWindow("Negativo", WINDOW_FREERATIO);

        createTrackbar("HMin","Video",nullptr,180,eventoTrack,NULL);
        createTrackbar("SMin","Video",nullptr,255,eventoTrack,NULL);
        createTrackbar("VMin","Video",nullptr,255,eventoTrack,NULL);

        createTrackbar("HMax","Video",nullptr,180,eventoTrack,NULL);
        createTrackbar("SMax","Video",nullptr,255,eventoTrack,NULL);
        createTrackbar("VMax","Video",nullptr,255,eventoTrack,NULL);

        setTrackbarPos("SMin", "Video", 22);
        setTrackbarPos("VMin", "Video", 44);

        setTrackbarPos("HMax", "Video", 29);
        setTrackbarPos("SMax", "Video", 255);
        setTrackbarPos("VMax", "Video", 255);

        int pixel = 0;
        Vec3b pixelColor, pixelNegativo;
        int promedio = 0;

        while(3==3){
            video >> frame;
            if(frame.empty()) break; // fin del video o camara desconectada

            flip(frame, frame, 1);
            cvtColor(frame, hsv, COLOR_BGR2HSV);
            cvtColor(frame, lab, COLOR_BGR2Lab);

            negativo = frame.clone();

            inRange(hsv, Scalar(
                getTrackbarPos("HMin","Video"), 
                getTrackbarPos("SMin","Video"), 
                getTrackbarPos("VMin","Video")), 
                Scalar(
                    getTrackbarPos("HMax","Video"), 
                    getTrackbarPos("SMax","Video"), 
                    getTrackbarPos("VMax","Video")), 
                binaria);

            for(int i=0;i<binaria.rows;i++){
                for(int j=0;j<binaria.cols;j++){
                    pixel = binaria.at<uchar>(i,j);

                    if(pixel==255){
                        pixelColor = frame.at<Vec3b>(i,j);
                        //pixelNegativo = Vec3b(255-pixelColor[0],255-pixelColor[1],255-pixelColor[2]);
                        //pixelNegativo = Vec3b(1, 1, 255);
                        //promedio = (pixelColor[0]+pixelColor[1]+pixelColor[2])/3;
                        //pixelNegativo = Vec3b(promedio, promedio, promedio);
                        pixelNegativo = Vec3b(pixelColor[2],pixelColor[1],pixelColor[0]);
                        negativo.at<Vec3b>(i,j) = pixelNegativo;
                    }
                }
            }
            

            imshow("Video", frame);
            imshow("HSV", hsv);
            imshow("Lab", lab);
            imshow("Binaria", binaria);
            imshow("Negativo", negativo);

            if(waitKey(23)==27){
                break;
            }
        }
        video.release();
        destroyAllWindows();
    }

    return 0;
}