// Procesamiento.hpp
// Práctica 2-1, Parte 1: funciones puras de procesamiento (sin cámara ni ventanas) para poder probarlas.
// Misma organización que el Ejemplo 0 del docente: declaraciones aquí, implementación en Procesamiento.cpp.
#pragma once

#include <opencv2/core/core.hpp>       // Mat, Scalar, Size
#include <opencv2/imgproc/imgproc.hpp> // cvtColor, inRange, morphologyEx, GaussianBlur, Sobel, Laplacian, Canny

using namespace cv;

// Rango HSV en la convención de OpenCV para imágenes de 8 bits: H en [0,180], S y V en [0,255].
// Si hMin > hMax el intervalo de matiz da la vuelta (útil para el rojo: [170,180] ∪ [0,10]).
struct RangoHSV {
    int hMin = 100, sMin = 80, vMin = 40;   // por defecto: azul (prenda azul)
    int hMax = 130, sMax = 255, vMax = 255;
};

// Recorta cada límite a su rango válido y ordena S y V (min <= max). H no se ordena: hMin > hMax = vuelta.
RangoHSV normalizarRango(RangoHSV r);

// A1. Segmentación: BGR -> HSV -> inRange -> limpieza morfológica (apertura y cierre con elipse).
// tamLimpieza: lado del elemento estructurante (se fuerza impar); <= 1 desactiva la limpieza.
// Devuelve CV_8UC1 con valores {0,255}, del mismo tamaño que el frame.
Mat segmentarHSV(const Mat &frameBGR, const RangoHSV &rango, int tamLimpieza);

// A2. Máscara dinámica β: CV_8UC1 {0,255} -> CV_32FC3 en [0,1] (convertTo con escala 1/255).
// radioSuavizado > 0 aplica GaussianBlur de lado 2r+1 a β: el borde pasa de escalón a rampa (sin "jaggies").
// opacidad en [0,1] escala β (1 = sustitución completa dentro de la máscara).
Mat mascaraBeta(const Mat &mascara, int radioSuavizado, double opacidad = 1.0);

// A3. Fusión algebraica en CV_32F: salida = (1-β)·base + β·textura, con cv::multiply; CV_8UC3 solo al final.
// base y textura: CV_8UC3 del mismo tamaño; beta: CV_32FC3 del mismo tamaño en [0,1].
Mat fusionarTextura(const Mat &baseBGR, const Mat &textura, const Mat &beta);

// B. Mezcla de canales: salida(x,y) = (1-α)·B(x,y) + α·R(x,y), α en [0,1]. Devuelve CV_8UC1 (escala de grises).
Mat mezclarCanales(const Mat &frameBGR, double alfa);

// C. Ejemplo 8 del docente (Canny) corregido: compone en "lienzo" (4 columnas x 2 filas, CV_8UC3)
// original | gris | gaussiano | laplaciano / sobel X | sobel Y | gradiente | Canny.
// razonPct: umbral alto = umbralBajo·razonPct/100 (se fuerza >= 100 para que alto >= bajo).
// elemento: elemento estructurante de la erosión del Laplaciano (vista aparte "morfologia").
// Los Mat de salida se reutilizan entre fotogramas: OpenCV solo reserva memoria si cambia el tamaño.
void lienzoBordes(const Mat &frameBGR, double umbralBajo, int razonPct, const Mat &elemento,
                  Mat &lienzo, Mat &morfologia);

// Lado válido para un elemento estructurante a partir de un trackbar: >= 1 e impar (centro bien definido).
int ladoKernel(int valorTrackbar);
