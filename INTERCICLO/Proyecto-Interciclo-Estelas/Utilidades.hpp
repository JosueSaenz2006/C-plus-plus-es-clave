// Utilidades.hpp
// Generador de estelas temporales: segmenta al sujeto restando un fondo de referencia,
// guarda sus siluetas anteriores en un buffer acotado y las compone con transparencia.
// Misma organización que el Ejemplo 0 del docente: declaración aquí, implementación en Utilidades.cpp.
#pragma once

#include <iostream> // Librería para entrada y salida de datos en consola
#include <string>   // Cadenas de texto
#include <vector>   // Listas dinámicas (contornos, canales)
#include <deque>    // Cola doble: buffer acotado de estelas (se agrega al final y se borra al inicio)

// Librerías de OpenCV
#include <opencv2/core/core.hpp>       // Estructuras básicas para representar imágenes (Mat, Scalar, Rect...)
#include <opencv2/imgproc/imgproc.hpp> // Procesamiento: GaussianBlur, threshold, morphologyEx, findContours...

using namespace std;
using namespace cv;

// Una estela es una silueta anterior del sujeto.
struct Estela {
    Mat silueta;     // CV_8UC3: píxeles del sujeto; fuera de la máscara queda en negro
    Mat mascara;     // CV_8UC1: 255 = sujeto, 0 = fondo
    int fotograma;   // posición temporal: número de fotograma en que se guardó
    double tiempoMs; // marca temporal del vídeo en milisegundos
    Rect caja;       // recuadro que ocupa la estela, incluido su contorno suave
    Mat color;       // CV_8UC3 (tamaño de la caja): silueta con el borroso aplicado
    Mat opacidad;    // CV_32FC1 (tamaño de la caja): 0..1, con el difuminado aplicado
};

class GeneradorEstelas{
    public:
        // Parámetros: los trackbars los cambian en cada fotograma y procesar() los valida.
        int umbral = 35;       // diferencia mínima con el fondo (0-255) para considerar un píxel "sujeto"
        int tamKernel = 7;     // tamaño del elemento estructurante de la limpieza morfológica (impar)
        int canny = 30;        // umbral bajo de Canny para los bordes nuevos del sujeto (0 = sin bordes; el alto es el doble)
        bool rellenoVertical = false; // rellena cada columna entre lo más alto y lo más bajo del sujeto (útil sentado
                                      // frente a la cámara; con brazos abiertos o al esquivar rellena de más)
        int maxEstelas = 6;    // cantidad máxima de siluetas anteriores en el buffer
        int separacion = 6;    // fotogramas entre una estela guardada y la siguiente
        int intensidad = 70;   // opacidad (%) de la estela más reciente
        int borroso = 5;       // radio del desenfoque de cada estela (0 = nítida)
        int difuminado = 10;   // radio del contorno suave de cada estela (0 = borde duro)
        bool efectoActivo = true;

        // Estado y resultados del último fotograma (las ventanas de depuración y las pruebas los leen).
        Mat fondo;               // fondo de referencia suavizado (vacío mientras se calibra)
        Mat mascaraActual;       // CV_8UC1: sujeto segmentado por resta con el fondo
        Mat bordesActuales;      // CV_8UC1: bordes nuevos (Canny) que se añadieron a la máscara
        Mat cambioFotogramas;    // CV_8UC1: resta con el fotograma anterior (Ejemplo 5), solo para comparar
        deque<Estela> historial; // estelas: la más antigua al inicio (front), la más reciente al final (back)
        int numeroFotograma = 0; // fotogramas válidos procesados
        int cuentaCalibracion;   // fotogramas que faltan para terminar de calibrar el fondo (0 = listo)

        GeneradorEstelas();
        void iniciarCalibracion(int fotogramasEspera);
        void fijarFondo(const Mat &imagenFondo);
        Mat procesar(const Mat &frame, double tiempoMs = 0.0);
        double alfaEstela(const Estela &estela) const;

    private:
        Mat acumulador;    // suma de fotogramas para promediar el fondo (CV_32FC3)
        Mat suaveAnterior; // fotograma anterior suavizado (para cambioFotogramas)
        Rect cajaSujeto;   // recuadro del sujeto segmentado en el fotograma actual

        void normalizarParametros();
        Mat segmentar(const Mat &frameSuave);
        void actualizarHistorial(const Mat &frame, double tiempoMs);
        void prepararEstela(Estela &estela) const;
        Mat componer(const Mat &frame);
};

// Diferencia absoluta por canal entre dos imágenes; 255 donde el mayor cambio supera el umbral.
Mat binarizarDiferencia(const Mat &a, const Mat &b, int umbral);
