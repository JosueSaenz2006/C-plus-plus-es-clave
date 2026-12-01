// Pruebas.cpp — autocomprobaciones matemáticas de la Parte 1 sin cámara web (CTest ejecuta cada ID por separado).
#include "../Procesamiento.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
using namespace std;

// Devuelve la condición; si falla, imprime cuál (texto y línea) para depurar.
#define VERIFICA(cond) ((cond) || (cerr << "    falla: " #cond " (Pruebas.cpp:" << __LINE__ << ")\n", false))

// Igualdad exacta: mismo tamaño, mismo tipo y diferencia máxima 0.
static bool igual(const Mat &a, const Mat &b){
    return a.size() == b.size() && a.type() == b.type() && norm(a, b, NORM_INF) == 0;
}
// Todos los píxeles a ±1 nivel del valor esperado (tolerancia de redondeo).
static bool cerca(const Mat &a, const Scalar &esperado){
    return norm(a, Mat(a.size(), a.type(), esperado), NORM_INF) <= 1;
}
template <class F> static bool lanzaInvalido(F f){
    try { f(); } catch(const invalid_argument &){ return true; }
    return false;
}

int main(int argc, char **argv){
    const Mat base(64, 64, CV_8UC3, Scalar(100, 150, 200)), textura(64, 64, CV_8UC3, Scalar(40, 90, 100));
    auto fusion = [&](float b){ return fusionarTextura(base, textura, Mat(base.size(), CV_32FC3, Scalar::all(b))); };
    Mat bgr(50, 50, CV_8UC3);
    randu(bgr, 0, 256); // cv::theRNG tiene semilla fija: patrón reproducible con todos los valores 0..255
    auto canal = [&](int c){ Mat m; extractChannel(bgr, m, c); return m; };

    const map<string, function<bool()>> pruebas = {
        {"T01_BETA_CERO", [&]{ return VERIFICA(igual(fusion(0), base)); }},     // β = 0 conserva la base exacta
        {"T02_BETA_UNO",  [&]{ return VERIFICA(igual(fusion(1), textura)); }},  // β = 1 conserva la textura exacta
        {"T03_BETA_MEDIO", [&]{ return VERIFICA(cerca(fusion(0.5f), Scalar(70, 120, 150))); }}, // round(0.5·b + 0.5·t)
        {"T04_ALFA_CERO", [&]{ return VERIFICA(igual(mezclarCanales(bgr, 0.0), canal(0))); }},   // α = 0: canal B
        {"T05_ALFA_UNO",  [&]{ return VERIFICA(igual(mezclarCanales(bgr, 1.0), canal(2))); }},   // α = 1: canal R
        {"T06_ALFA_MEDIO", [&]{ // (B + R) / 2 con B = 100 y R = 200
            return VERIFICA(cerca(mezclarCanales(Mat(20, 20, CV_8UC3, Scalar(100, 50, 200)), 0.5), Scalar(150))); }},
        {"T07_MASCARA_BETA", [&]{ // CV_8UC1 -> CV_32FC3 en [0,1]: ~1 dentro, ~0 fuera y rampa en el borde (sin escalón)
            Mat m = Mat::zeros(80, 120, CV_8UC1);
            rectangle(m, Rect(20, 20, 40, 40), Scalar(255), FILLED);
            const Mat beta = mascaraBeta(m, 3);
            double lo, hi;
            minMaxIdx(beta.reshape(1), &lo, &hi);
            const Vec3f dentro = beta.at<Vec3f>(40, 40), fuera = beta.at<Vec3f>(5, 5), borde = beta.at<Vec3f>(20, 40);
            return VERIFICA(beta.size() == m.size() && beta.type() == CV_32FC3)
                && VERIFICA(lo >= 0.0 && hi <= 1.0)
                && VERIFICA(min({dentro[0], dentro[1], dentro[2]}) > 0.95f)
                && VERIFICA(max({fuera[0], fuera[1], fuera[2]}) < 0.01f)
                && VERIFICA(borde[0] > 0.05f && borde[0] < 0.95f); }},
        {"T08_RANGO_PIXELES", [&]{ // 255 y 0 se conservan exactos: ni desbordamiento ni subdesbordamiento
            const Mat beta(50, 50, CV_32FC3, Scalar::all(0.7));
            const Mat blanco(50, 50, CV_8UC3, Scalar::all(255)), negro(50, 50, CV_8UC3, Scalar::all(0));
            return VERIFICA(igual(fusionarTextura(blanco, blanco, beta), blanco))
                && VERIFICA(igual(fusionarTextura(negro, negro, beta), negro)); }},
        {"T09_EXCEPCIONES", [&]{ // entradas inválidas -> std::invalid_argument
            const Mat vacio, otroTamano(30, 30, CV_8UC3, Scalar::all(1)), beta(64, 64, CV_32FC3, Scalar::all(0.5));
            const Mat betaFuera(64, 64, CV_32FC3, Scalar::all(1.5));
            return VERIFICA(lanzaInvalido([&]{ fusionarTextura(vacio, textura, beta); }))        // frame vacío
                && VERIFICA(lanzaInvalido([&]{ fusionarTextura(base, otroTamano, beta); }))      // tamaños distintos
                && VERIFICA(lanzaInvalido([&]{ fusionarTextura(base, textura, betaFuera); }))    // β fuera de [0,1]
                && VERIFICA(lanzaInvalido([&]{ mezclarCanales(base, 1.5); })); }},               // α > 1
        {"T10_LIENZO_DOCENTE", [&]{ // 8 vistas en 4 columnas x 2 filas: original en la celda 0 y gris en la 1
            Mat lienzo, morf, gris;
            lienzoBordes(bgr, 50.0, 130, getStructuringElement(MORPH_CROSS, Size(3, 3)), lienzo, morf);
            cvtColor(bgr, gris, COLOR_BGR2GRAY);
            cvtColor(gris, gris, COLOR_GRAY2BGR);
            const int w = bgr.cols, h = bgr.rows;
            return VERIFICA(lienzo.size() == Size(4 * w, 2 * h) && lienzo.type() == CV_8UC3) && VERIFICA(!morf.empty())
                && VERIFICA(igual(lienzo(Rect(0, 0, w, h)), bgr))
                && VERIFICA(igual(lienzo(Rect(w, 0, w, h)), gris)); }},
        {"T11_SEGMENTACION_HSV", [&]{ // azul por defecto, rojo con vuelta del matiz, límites cruzados o fuera de rango
            Mat f(40, 60, CV_8UC3, Scalar(128, 128, 128)), azul = Mat::zeros(40, 60, CV_8UC1);
            f(Rect(5, 5, 20, 20)).setTo(Scalar(220, 70, 20)); // prenda azul: H ≈ 112, S ≈ 232, V = 220
            f(Rect(35, 5, 20, 20)).setTo(Scalar(0, 0, 255));  // rojo puro: H = 0
            azul(Rect(5, 5, 20, 20)).setTo(255);
            const Mat rojo = segmentarHSV(f, {170, 80, 40, 10, 255, 255}, 0);
            return VERIFICA(igual(segmentarHSV(f, RangoHSV{}, 0), azul))
                && VERIFICA(igual(segmentarHSV(f, {100, 255, 255, 130, 80, 40}, 0), azul))      // S y V cruzados
                && VERIFICA(countNonZero(rojo) == 400 && countNonZero(rojo(Rect(35, 5, 20, 20))) == 400)
                && VERIFICA(countNonZero(segmentarHSV(f, {200, 80, 40, 190, 255, 255}, 0)) == 0); }}, // H a 180
    };

    const string id = argc > 1 ? argv[1] : "ALL";
    int total = 0, superadas = 0;
    for(const auto &[nombre, prueba] : pruebas){
        if(id != "ALL" && id != nombre) continue;
        const bool ok = prueba();
        total++;
        superadas += ok;
        cout << (ok ? "[PASS] " : "[FAIL] ") << nombre << endl;
    }
    cout << superadas << "/" << total << " pruebas superadas" << endl;
    return total > 0 && superadas == total ? 0 : 1; // un ID desconocido (0 pruebas) cuenta como fallo
}
