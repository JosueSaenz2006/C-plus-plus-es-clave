// Procesamiento.cpp — implementación de Procesamiento.hpp. Valida en la frontera: frame vacío, tipos,
// tamaños y parámetros fuera de rango lanzan std::invalid_argument con un mensaje en español.
#include "Procesamiento.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
using namespace std;

static void exigir(bool condicion, const string &mensaje){ if(!condicion) throw invalid_argument(mensaje); }

static void exigirBGR(const Mat &m, const string &nombre){
    exigir(!m.empty(), nombre + " vacío");
    exigir(m.type() == CV_8UC3, nombre + " debe ser CV_8UC3 (BGR de 8 bits)");
}

int ladoKernel(int valorTrackbar){ return max(1, valorTrackbar) | 1; } // 0 -> 1, 4 -> 5: nunca tamaño cero ni par

Mat segmentarHSV(const Mat &frameBGR, const RangoHSV &rango, int tamLimpieza){
    exigirBGR(frameBGR, "frame");
    RangoHSV r = rango; // los trackbars de mínimo y máximo pueden cruzarse: S y V se ordenan
    r.hMin = clamp(r.hMin, 0, 180); r.hMax = clamp(r.hMax, 0, 180);
    r.sMin = clamp(r.sMin, 0, 255); r.sMax = clamp(r.sMax, 0, 255);
    r.vMin = clamp(r.vMin, 0, 255); r.vMax = clamp(r.vMax, 0, 255);
    if(r.sMin > r.sMax) swap(r.sMin, r.sMax);
    if(r.vMin > r.vMax) swap(r.vMin, r.vMax);

    Mat hsv, mascara;
    cvtColor(frameBGR, hsv, COLOR_BGR2HSV);
    const bool vuelta = r.hMin > r.hMax; // rojo: [hMin,180] ∪ [0,hMax]
    inRange(hsv, Scalar(r.hMin, r.sMin, r.vMin), Scalar(vuelta ? 180 : r.hMax, r.sMax, r.vMax), mascara);
    if(vuelta){
        Mat baja;
        inRange(hsv, Scalar(0, r.sMin, r.vMin), Scalar(r.hMax, r.sMax, r.vMax), baja);
        bitwise_or(mascara, baja, mascara);
    }
    if(tamLimpieza > 1){
        const int lado = ladoKernel(tamLimpieza);
        const Mat elemento = getStructuringElement(MORPH_ELLIPSE, Size(lado, lado));
        morphologyEx(mascara, mascara, MORPH_OPEN, elemento);  // quita puntos aislados (falsos positivos)
        morphologyEx(mascara, mascara, MORPH_CLOSE, elemento); // rellena huecos pequeños de la prenda
    }
    return mascara;
}

Mat mascaraBeta(const Mat &mascara, int radioSuavizado, double opacidad){
    exigir(!mascara.empty() && mascara.type() == CV_8UC1, "la máscara debe ser CV_8UC1 no vacía");
    exigir(radioSuavizado >= 0, "radio de suavizado negativo");
    exigir(opacidad >= 0.0 && opacidad <= 1.0, "opacidad fuera de [0,1]"); // la comparación también rechaza NaN
    Mat beta;
    mascara.convertTo(beta, CV_32F, opacidad / 255.0); // {0,255} -> {0, opacidad}
    if(radioSuavizado > 0) // promedio ponderado: sigue en [0, opacidad]
        GaussianBlur(beta, beta, Size(2 * radioSuavizado + 1, 2 * radioSuavizado + 1), 0);
    cvtColor(beta, beta, COLOR_GRAY2BGR); // CV_32FC3: el mismo β para los tres canales
    return beta;
}

Mat fusionarTextura(const Mat &baseBGR, const Mat &textura, const Mat &beta){
    exigirBGR(baseBGR, "frame base");
    exigirBGR(textura, "textura");
    exigir(beta.type() == CV_32FC3, "β debe ser CV_32FC3");
    exigir(textura.size() == baseBGR.size() && beta.size() == baseBGR.size(),
           "frame, textura y β deben tener el mismo tamaño");
    double bMin, bMax; // minMaxIdx (SIMD) en lugar de checkRange: ~10 veces más rápido por fotograma
    minMaxIdx(beta.reshape(1), &bMin, &bMax);
    exigir(bMin >= -1e-6 && bMax <= 1.0 + 1e-6, "β fuera de [0,1]");

    Mat base32, textura32, unoMenosBeta, salida;
    baseBGR.convertTo(base32, CV_32F); // intensidades 0..255 en float: sin desbordamiento en los productos
    textura.convertTo(textura32, CV_32F);
    subtract(Scalar::all(1.0), beta, unoMenosBeta); // (1-β)
    multiply(base32, unoMenosBeta, base32);         // (1-β)·base, producto elemento a elemento
    multiply(textura32, beta, textura32);           // β·textura
    add(base32, textura32, base32);                 // combinación convexa: queda en [0,255]
    base32.convertTo(salida, CV_8U);                // única conversión a 8 bits (redondeo y saturación)
    return salida;
}

Mat mezclarCanales(const Mat &frameBGR, double alfa){
    exigirBGR(frameBGR, "frame");
    exigir(alfa >= 0.0 && alfa <= 1.0, "α fuera de [0,1]"); // la comparación también rechaza NaN
    Mat canales[3], salida;
    split(frameBGR, canales); // orden BGR de OpenCV: [0] = B, [2] = R
    addWeighted(canales[0], 1.0 - alfa, canales[2], alfa, 0.0, salida); // (1-α)·B + α·R, CV_8UC1
    return salida;
}

void lienzoBordes(const Mat &frameBGR, double umbralBajo, int razonPct, const Mat &elemento,
                  Mat &lienzo, Mat &morfologia){
    exigirBGR(frameBGR, "frame");
    exigir(umbralBajo >= 0.0, "umbral bajo de Canny negativo");
    exigir(!elemento.empty(), "elemento estructurante vacío");

    // static: se reservan una vez y se reutilizan en cada fotograma (la aplicación usa un solo hilo).
    static Mat gris, gauss, lap16, lap, gx16, gx, gy16, gy, gradiente, canny;
    cvtColor(frameBGR, gris, COLOR_BGR2GRAY);
    GaussianBlur(gris, gauss, Size(5, 5), 1.73, 1.73);   // mismos parámetros que el docente
    Laplacian(gauss, lap16, CV_16S, 5);                   // CV_16S: conserva las respuestas negativas
    convertScaleAbs(lap16, lap);
    Sobel(gauss, gx16, CV_16S, 1, 0);
    Sobel(gauss, gy16, CV_16S, 0, 1);
    convertScaleAbs(gx16, gx);
    convertScaleAbs(gy16, gy);
    addWeighted(gx, 0.5, gy, 0.5, 0, gradiente);          // aproximación |Gx|/2 + |Gy|/2 del docente
    // Como el docente, Canny recibe el gris sin suavizar: cv::Canny no aplica un gaussiano interno.
    Canny(gris, canny, umbralBajo, umbralBajo * max(100, razonPct) / 100.0);
    morphologyEx(lap, morfologia, MORPH_ERODE, elemento); // el original la calculaba sin mostrarla: va a otra ventana

    const int w = frameBGR.cols, h = frameBGR.rows;
    lienzo.create(2 * h, 4 * w, CV_8UC3); // no reserva de nuevo si el tamaño no cambia
    frameBGR.copyTo(lienzo(Rect(0, 0, w, h)));
    const Mat *vistas[] = {&gris, &gauss, &lap, &gx, &gy, &gradiente, &canny}; // celdas 1..7 en orden de lectura
    for(int i = 1; i < 8; i++){
        Mat celda = lienzo(Rect(i % 4 * w, i / 4 * h, w, h));
        cvtColor(*vistas[i - 1], celda, COLOR_GRAY2BGR);
    }
}
