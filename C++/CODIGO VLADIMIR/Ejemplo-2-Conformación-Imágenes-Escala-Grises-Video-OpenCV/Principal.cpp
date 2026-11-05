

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


int main(int argc, char *argv[]){
    // Realizamos la lectura de la imagen
    Mat imagen = imread("San-Basilio.jpg"); // Si no se especifica la forma de carga, siempre va a cargar la imagen a color
    //Mat imagen = imread("San-Basilio.jpg", IMREAD_GRAYSCALE);

    // Escalamos la imagen
    resize(imagen, imagen, Size(), 0.7, 0.7);

    Mat grisI;

    cvtColor(imagen, grisI, COLOR_BGR2GRAY);

    // Creación de una ventana llamada (Imagen)
    namedWindow("Imagen", WINDOW_FREERATIO);
    namedWindow("ImagenG", WINDOW_FREERATIO);

    imshow("Imagen", imagen);
    imshow("ImagenG", grisI);

    waitKey(0);

    destroyAllWindows();

    // Captura de vídeo y conversión del espacio de color
    // Sin argumento usa la webcam; con argumento abre un archivo de video: ./vision.bin video.mp4
    VideoCapture video = argc > 1 ? VideoCapture(argv[1]) : VideoCapture(0);
    if(!video.isOpened()) cerr << "No se pudo abrir la camara ni el video. Uso: ./vision.bin [video.mp4]" << endl;

    if(video.isOpened()){
        Mat frame;

        namedWindow("Video", WINDOW_FREERATIO);
        namedWindow("Gris", WINDOW_FREERATIO);
        namedWindow("GrisF", WINDOW_FREERATIO);

        Vec3b pixelColor;
        Mat gris = Mat::zeros(Size(frame.cols, frame.rows), CV_8UC1);
        Mat grisF = Mat::zeros(Size(frame.cols, frame.rows), CV_8UC1);

        while(3==3){
            video >> frame;
            if(frame.empty()) break; // fin del video o camara desconectada

            flip(frame, frame, 1);

            gris = Mat::zeros(Size(frame.cols, frame.rows), CV_8UC1);
            grisF = Mat::zeros(Size(frame.cols, frame.rows), CV_8UC1);

            // Manipulación de pixeles
            for(int i=0;i<frame.rows;i++){
                for(int j=0;j<frame.cols;j++){
                    pixelColor = frame.at<Vec3b>(i,j);

                    gris.at<uchar>(i,j) = (pixelColor[0]+pixelColor[1]+pixelColor[2])/3;
                    grisF.at<uchar>(i,j) = 0.114*pixelColor[0]+0.587*pixelColor[1]+pixelColor[2]*0.299;
                }
            }

            imshow("Video", frame);
            imshow("Gris", gris);
            imshow("GrisF", grisF);

            if(waitKey(23)==27){
                break;
            }
        }
        video.release();
        destroyAllWindows();
    }

    return 0;
}