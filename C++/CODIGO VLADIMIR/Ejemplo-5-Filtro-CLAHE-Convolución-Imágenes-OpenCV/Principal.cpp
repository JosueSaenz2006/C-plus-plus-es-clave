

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

    Mat img1 = imread("Imagen1.jpeg", IMREAD_GRAYSCALE);
    Mat equalizada;
    Mat equalizadaCLAHE;

    Ptr<CLAHE> clahe = createCLAHE();
    clahe->setClipLimit(40);
    clahe->setTilesGridSize(Size(8,8)); 
    
    clahe->apply(img1, equalizadaCLAHE);

    equalizeHist(img1, equalizada);

    namedWindow("Imagen", WINDOW_AUTOSIZE);
    namedWindow("Histograma", WINDOW_AUTOSIZE);
    namedWindow("Equalizada", WINDOW_AUTOSIZE);
    namedWindow("EqualizadaCLAHE", WINDOW_AUTOSIZE);

    int *histo = new int[256];

    for(int i=0;i<256;i++){
        histo[i] = 0;
    }

    int pixel = 0;
    ofstream histograma("histo.csv", ios::out);

    for(int i=0;i<img1.rows;i++){
        for(int j=0;j<img1.cols;j++){
            pixel = img1.at<uchar>(i,j);

            histo[pixel]++;
        }
    }

    Mat lienzo = Mat::zeros(Size(1024, 768), CV_8UC3);
    double maximo = 0;

    for(int i=0;i<256;i++){
        histograma << histo[i] << endl;
        if(histo[i]>maximo)
            maximo = histo[i];
    }

    double valor = 0.0;

    for(int i=0,j=0;j<256;i+=4,j++){
        valor = (((double)histo[j])*768.0)/maximo;
        cout << valor << endl;
        line(lienzo, Point(i,768), Point(i,768-valor),Scalar(3,3,233),2.0);
    }

    putText(lienzo, "Histograma", Point(333, 27), FONT_HERSHEY_SIMPLEX, 1.0, Scalar(3,233,233));

    imwrite("Histograma.png", lienzo);
    imwrite("Ecualizada.png", equalizada);

    histograma.close();

    imshow("Imagen", img1);
    imshow("Histograma", lienzo);
    imshow("Equalizada", equalizada);
    imshow("EqualizadaCLAHE", equalizadaCLAHE);

    waitKey(0);

    destroyAllWindows();

    delete [] histo;

    // Sin argumento usa la webcam; con argumento abre un archivo de video: ./vision.bin video.mp4
    VideoCapture video = argc > 1 ? VideoCapture(argv[1]) : VideoCapture(0);
    if(!video.isOpened()) cerr << "No se pudo abrir la camara ni el video. Uso: ./vision.bin [video.mp4]" << endl;
    
    if(video.isOpened()){
        //namedWindow("Video", WINDOW_AUTOSIZE);
        //namedWindow("Gris", WINDOW_AUTOSIZE);
        //namedWindow("Media", WINDOW_AUTOSIZE);
        namedWindow("Lienzo", WINDOW_AUTOSIZE);

        Mat frame;
        Mat gris;
        Mat media;
        Mat lienzo;
        Mat tmp;
        Mat resta;
        Mat anterior;

        while(3==3){
            video >> frame;
            if(frame.empty()) break; // fin del video o camara desconectada
            resize(frame, frame, Size(), 0.7, 0.7);
            cvtColor(frame, gris, COLOR_BGR2GRAY);

            medianBlur(gris, media, 5);

            if(anterior.empty()){
                anterior = gris.clone();
            }

            absdiff(gris, anterior, resta);
            anterior = gris.clone();

            if(lienzo.empty()){
                lienzo = Mat::zeros(Size(frame.cols*3, frame.rows*2), CV_8UC3);
            }

            frame.copyTo(lienzo(Rect(0,0,frame.cols,frame.rows)));
            cvtColor(gris, tmp, COLOR_GRAY2BGR);

            tmp.copyTo(lienzo(Rect(frame.cols,0,frame.cols,frame.rows)));

            cvtColor(media, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(frame.cols*2,0,frame.cols,frame.rows)));

            cvtColor(resta, tmp, COLOR_GRAY2BGR);
            tmp.copyTo(lienzo(Rect(0,frame.rows,frame.cols,frame.rows)));

            //imshow("Video", frame);
            //imshow("Gris", gris);
            //imshow("Media", media);

            imshow("Lienzo", lienzo);

            if(waitKey(23)==27)
                break;
        }

        video.release();
        destroyAllWindows();
    }

    return 0;
}