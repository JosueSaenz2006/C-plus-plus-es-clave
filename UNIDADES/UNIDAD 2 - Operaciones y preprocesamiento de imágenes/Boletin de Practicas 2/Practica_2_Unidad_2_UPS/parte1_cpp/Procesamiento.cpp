// Procesamiento.cpp
// Implementación de las funciones de Procesamiento.hpp. Valida en la frontera: frame vacío, tipos,
// tamaños y parámetros fuera de rango lanzan std::invalid_argument con un mensaje en español.
#include "Procesamiento.hpp"

#include <algorithm> // std::clamp, std::max
#include <cmath>     // std::isfinite
#include <stdexcept> // std::invalid_argument
#include <string>
#include <vector>

using namespace std;

static void exigir(bool condicion, const string &mensaje){
    if(!condicion) throw invalid_argument(mensaje);
}

static void exigirBGR(const Mat &m, const string &nombre){
    exigir(!m.empty(), nombre + " vacío");
    exigir(m.type() == CV_8UC3, nombre + " debe ser CV_8UC3 (BGR de 8 bits)");
}

RangoHSV normalizarRango(RangoHSV r){
    r.hMin = clamp(r.hMin, 0, 180); r.hMax = clamp(r.hMax, 0, 180);
    r.sMin = clamp(r.sMin, 0, 255); r.sMax = clamp(r.sMax, 0, 255);
    r.vMin = clamp(r.vMin, 0, 255); r.vMax = clamp(r.vMax, 0, 255);
    if(r.sMin > r.sMax) swap(r.sMin, r.sMax);
    if(r.vMin > r.vMax) swap(r.vMin, r.vMax);
    return r;
}

int ladoKernel(int valorTrackbar){
    return max(1, valorTrackbar) | 1; // 0 -> 1, 4 -> 5: nunca tamaño cero ni par
}

Mat segmentarHSV(const Mat &frameBGR, const RangoHSV &rangoEntrada, int tamLimpieza){
    exigirBGR(frameBGR, "frame");
    const RangoHSV r = normalizarRango(rangoEntrada);

    Mat hsv, mascara;
    cvtColor(frameBGR, hsv, COLOR_BGR2HSV);
    if(r.hMin <= r.hMax){
        inRange(hsv, Scalar(r.hMin, r.sMin, r.vMin), Scalar(r.hMax, r.sMax, r.vMax), mascara);
    } else { // el matiz da la vuelta en 180 (rojo)
        Mat parteAlta, parteBaja;
        inRange(hsv, Scalar(r.hMin, r.sMin, r.vMin), Scalar(180, r.sMax, r.vMax), parteAlta);
        inRange(hsv, Scalar(0, r.sMin, r.vMin), Scalar(r.hMax, r.sMax, r.vMax), parteBaja);
        bitwise_or(parteAlta, parteBaja, mascara);
    }

    if(tamLimpieza > 1){
        const int lado = ladoKernel(tamLimpieza);
        Mat elemento = getStructuringElement(MORPH_ELLIPSE, Size(lado, lado));
        morphologyEx(mascara, mascara, MORPH_OPEN, elemento);  // quita puntos aislados (falsos positivos)
        morphologyEx(mascara, mascara, MORPH_CLOSE, elemento); // rellena huecos pequeños de la prenda
    }
    return mascara;
}

Mat mascaraBeta(const Mat &mascara, int radioSuavizado, double opacidad){
    exigir(!mascara.empty(), "máscara vacía");
    exigir(mascara.type() == CV_8UC1, "la máscara debe ser CV_8UC1");
    exigir(radioSuavizado >= 0, "radio de suavizado negativo");
    exigir(std::isfinite(opacidad) && opacidad >= 0.0 && opacidad <= 1.0, "opacidad fuera de [0,1]");

    Mat beta1;
    mascara.convertTo(beta1, CV_32F, opacidad / 255.0); // {0,255} -> {0, opacidad}
    if(radioSuavizado > 0){
        const int lado = 2 * radioSuavizado + 1;
        GaussianBlur(beta1, beta1, Size(lado, lado), 0); // promedio ponderado: sigue en [0, opacidad]
    }
    Mat beta3;
    cvtColor(beta1, beta3, COLOR_GRAY2BGR); // CV_32FC3: el mismo β para los tres canales
    return beta3;
}

Mat fusionarTextura(const Mat &baseBGR, const Mat &textura, const Mat &beta){
    exigirBGR(baseBGR, "frame base");
    exigirBGR(textura, "textura");
    exigir(!beta.empty() && beta.type() == CV_32FC3, "β debe ser CV_32FC3");
    exigir(textura.size() == baseBGR.size() && beta.size() == baseBGR.size(),
           "frame, textura y β deben tener el mismo tamaño");
    double bMin, bMax;
    minMaxIdx(beta.reshape(1), &bMin, &bMax);
    exigir(bMin >= -1e-6 && bMax <= 1.0 + 1e-6, "β fuera de [0,1]");

    Mat base32, textura32, unoMenosBeta, parteBase, parteTextura, salida32, salida;
    baseBGR.convertTo(base32, CV_32FC3); // intensidades 0..255 en float: sin desbordamiento en los productos
    textura.convertTo(textura32, CV_32FC3);
    subtract(Scalar::all(1.0), beta, unoMenosBeta);   // (1-β)
    multiply(base32, unoMenosBeta, parteBase);         // (1-β)·base, producto elemento a elemento
    multiply(textura32, beta, parteTextura);           // β·textura
    add(parteBase, parteTextura, salida32);            // combinación convexa: queda en [0,255]
    salida32.convertTo(salida, CV_8UC3);               // única conversión a 8 bits (redondeo y saturación)
    return salida;
}

Mat mezclarCanales(const Mat &frameBGR, double alfa){
    exigirBGR(frameBGR, "frame");
    exigir(std::isfinite(alfa) && alfa >= 0.0 && alfa <= 1.0, "α fuera de [0,1]");
    vector<Mat> canales;
    split(frameBGR, canales); // canales[0] = B, canales[1] = G, canales[2] = R (orden BGR de OpenCV)
    Mat salida;
    addWeighted(canales[0], 1.0 - alfa, canales[2], alfa, 0.0, salida); // (1-α)·B + α·R, CV_8UC1
    return salida;
}

void lienzoBordes(const Mat &frameBGR, double umbralBajo, int razonPct, const Mat &elemento,
                  Mat &lienzo, Mat &morfologia){
    exigirBGR(frameBGR, "frame");
    exigir(umbralBajo >= 0.0, "umbral bajo de Canny negativo");
    exigir(!elemento.empty(), "elemento estructurante vacío");

    // static: se reservan una vez y se reutilizan en cada fotograma (la aplicación usa un solo hilo).
    static Mat gris, imgGauss, gX, gY, gXPos, gYPos, gradiente, laplaciano, laplacianoAbs, canny;
    const int w = frameBGR.cols, h = frameBGR.rows;
    lienzo.create(h * 2, w * 4, CV_8UC3); // no reserva de nuevo si el tamaño no cambia

    auto celda = [&](int col, int fila){ return lienzo(Rect(col * w, fila * h, w, h)); };
    auto ponerGris = [&](const Mat &g, int col, int fila){ Mat roi = celda(col, fila); cvtColor(g, roi, COLOR_GRAY2BGR); };

    frameBGR.copyTo(celda(0, 0));
    cvtColor(frameBGR, gris, COLOR_BGR2GRAY);
    ponerGris(gris, 1, 0);

    GaussianBlur(gris, imgGauss, Size(5, 5), 1.73, 1.73); // mismos parámetros que el docente
    ponerGris(imgGauss, 2, 0);

    Laplacian(imgGauss, laplaciano, CV_16S, 5, 1, 0);      // CV_16S: conserva respuestas negativas
    convertScaleAbs(laplaciano, laplacianoAbs);
    ponerGris(laplacianoAbs, 3, 0);

    Sobel(imgGauss, gX, CV_16S, 1, 0, 3, 1, 0);
    Sobel(imgGauss, gY, CV_16S, 0, 1, 3, 1, 0);
    convertScaleAbs(gX, gXPos);
    convertScaleAbs(gY, gYPos);
    ponerGris(gXPos, 0, 1);
    ponerGris(gYPos, 1, 1);
    addWeighted(gXPos, 0.5, gYPos, 0.5, 0, gradiente);     // aproximación |Gx|/2 + |Gy|/2 del docente
    ponerGris(gradiente, 2, 1);

    // Como el docente, Canny recibe el gris sin suavizar: cv::Canny no aplica un gaussiano interno.
    const double umbralAlto = umbralBajo * max(100, razonPct) / 100.0;
    Canny(gris, canny, umbralBajo, umbralAlto, 3, false);
    ponerGris(canny, 3, 1);

    // En el original la erosión se calculaba y no se mostraba; aquí se devuelve para una ventana aparte.
    morphologyEx(laplacianoAbs, morfologia, MORPH_ERODE, elemento);
}
