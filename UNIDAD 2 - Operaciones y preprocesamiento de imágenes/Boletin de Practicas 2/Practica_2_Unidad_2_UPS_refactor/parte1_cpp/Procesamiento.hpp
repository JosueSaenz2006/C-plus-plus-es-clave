// Procesamiento.hpp — Práctica 2-1, Parte 1: funciones puras (sin cámara ni ventanas) para poder probarlas.
// Misma organización que el Ejemplo 0 del docente: declaraciones aquí, implementación en Procesamiento.cpp.
// Todas validan sus entradas y lanzan std::invalid_argument con un mensaje en español.
#pragma once
#include <opencv2/imgproc.hpp>
using namespace cv;

// Rango HSV de OpenCV para 8 bits (H en [0,180], S y V en [0,255]); por defecto, prenda azul.
// hMin > hMax hace que el matiz dé la vuelta en 180 (rojo: [170,180] ∪ [0,10]).
struct RangoHSV { int hMin = 100, sMin = 80, vMin = 40, hMax = 130, sMax = 255, vMax = 255; };

// A1. BGR -> HSV -> inRange -> apertura y cierre elípticos de lado tamLimpieza (<= 1: sin limpieza). CV_8UC1 {0,255}.
// Antes recorta cada límite a su intervalo válido y ordena S y V (min <= max); H no se ordena (vuelta del rojo).
Mat segmentarHSV(const Mat &frameBGR, const RangoHSV &rango, int tamLimpieza);

// A2. Máscara dinámica β: CV_8UC1 {0,255} -> CV_32FC3 en [0, opacidad] (convertTo con escala opacidad/255).
// radioSuavizado > 0 aplica un gaussiano de lado 2r+1: el borde pasa de escalón a rampa (sin "jaggies").
Mat mascaraBeta(const Mat &mascara, int radioSuavizado, double opacidad = 1.0);

// A3. salida = (1-β)·base + β·textura en CV_32F con cv::multiply; CV_8UC3 solo al final. Las tres del mismo tamaño.
Mat fusionarTextura(const Mat &baseBGR, const Mat &textura, const Mat &beta);

// B. salida(x,y) = (1-α)·B(x,y) + α·R(x,y), α en [0,1]. Devuelve CV_8UC1 (escala de grises).
Mat mezclarCanales(const Mat &frameBGR, double alfa);

// C. Ejemplo 8 del docente corregido: lienzo 4x2 (CV_8UC3)
//    original | gris | gaussiano | laplaciano / sobel X | sobel Y | gradiente | Canny.
// Umbral alto de Canny = umbralBajo·max(100, razonPct)/100 (alto >= bajo); morfologia = erosión del Laplaciano.
void lienzoBordes(const Mat &frameBGR, double umbralBajo, int razonPct, const Mat &elemento,
                  Mat &lienzo, Mat &morfologia);

// Lado válido de un elemento estructurante a partir de un trackbar: >= 1 e impar (centro bien definido).
int ladoKernel(int valorTrackbar);
