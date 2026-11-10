// Pruebas.cpp
// Suite de pruebas unitarias y autocomprobaciones para la Parte 1 (C++).
// Valida matemáticamente y sin necesidad de cámara web:
// 1. β = 0 conserva exactamente la imagen original base.
// 2. β = 1 conserva exactamente la textura.
// 3. β = 0.5 produce la combinación convexa esperada.
// 4. α = 0 produce exactamente el canal B en escala de grises.
// 5. α = 1 produce exactamente el canal R en escala de grises.
// 6. α = 0.5 produce el promedio aritmético exacto entre canales B y R.
// 7. Dimensiones y tipos de datos de las máscaras (CV_8UC1 -> CV_32FC3 en [0.0, 1.0]).
// 8. Rango de píxeles resultante acotado estrictamente a [0, 255] sin overflow ni underflow.
// 9. Detección y manejo de errores ante entradas inválidas (imágenes vacías, dimensiones incompatibles, parámetros fuera de rango).
// 10. Generación correcta del lienzo docente de 8 vistas (4x2) y tipos esperados.

#include "../Procesamiento.hpp"

#include <iostream>
#include <cassert>
#include <cmath>
#include <stdexcept>
#include <vector>

using namespace std;
using namespace cv;

#define TEST_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            cerr << "[FALLO] " << msg << " (" << __FILE__ << ":" << __LINE__ << ")" << endl; \
            return false; \
        } \
    } while(0)

// Test 1: β = 0 conserva exactamente la base
bool test_beta_cero() {
    Mat base(100, 100, CV_8UC3, Scalar(120, 50, 200));
    Mat textura(100, 100, CV_8UC3, Scalar(10, 240, 70));
    Mat beta(100, 100, CV_32FC3, Scalar(0.0f, 0.0f, 0.0f));

    Mat salida = fusionarTextura(base, textura, beta);
    TEST_ASSERT(salida.size() == base.size(), "Tamaño incorrecto en β=0");
    TEST_ASSERT(salida.type() == CV_8UC3, "Tipo incorrecto en β=0");

    Mat diff;
    absdiff(salida, base, diff);
    Scalar sumaDiff = sum(diff);
    TEST_ASSERT(sumaDiff[0] == 0 && sumaDiff[1] == 0 && sumaDiff[2] == 0,
                "La salida para β=0 debe ser idéntica a la imagen base");
    return true;
}

// Test 2: β = 1 conserva exactamente la textura
bool test_beta_uno() {
    Mat base(100, 100, CV_8UC3, Scalar(120, 50, 200));
    Mat textura(100, 100, CV_8UC3, Scalar(10, 240, 70));
    Mat beta(100, 100, CV_32FC3, Scalar(1.0f, 1.0f, 1.0f));

    Mat salida = fusionarTextura(base, textura, beta);
    Mat diff;
    absdiff(salida, textura, diff);
    Scalar sumaDiff = sum(diff);
    TEST_ASSERT(sumaDiff[0] == 0 && sumaDiff[1] == 0 && sumaDiff[2] == 0,
                "La salida para β=1 debe ser idéntica a la textura externa");
    return true;
}

// Test 3: β = 0.5 produce la mezcla esperada: (1-0.5)*base + 0.5*textura
bool test_beta_medio() {
    Mat base(64, 64, CV_8UC3, Scalar(100, 150, 200));
    Mat textura(64, 64, CV_8UC3, Scalar(40, 90, 100));
    Mat beta(64, 64, CV_32FC3, Scalar(0.5f, 0.5f, 0.5f));

    Mat salida = fusionarTextura(base, textura, beta);
    Vec3b pixelEsperado(
        (uchar)std::round(0.5 * 100 + 0.5 * 40),  // 70
        (uchar)std::round(0.5 * 150 + 0.5 * 90),  // 120
        (uchar)std::round(0.5 * 200 + 0.5 * 100)  // 150
    );

    Vec3b pixelObtenido = salida.at<Vec3b>(32, 32);
    TEST_ASSERT(std::abs(pixelObtenido[0] - pixelEsperado[0]) <= 1 &&
                std::abs(pixelObtenido[1] - pixelEsperado[1]) <= 1 &&
                std::abs(pixelObtenido[2] - pixelEsperado[2]) <= 1,
                "La mezcla con β=0.5 difiere del valor esperado");
    return true;
}

// Test 4: α = 0 muestra exactamente el canal B en escala de grises
bool test_alfa_cero() {
    Mat frame(50, 50, CV_8UC3);
    for (int r = 0; r < frame.rows; ++r) {
        for (int c = 0; c < frame.cols; ++c) {
            frame.at<Vec3b>(r, c) = Vec3b((uchar)(c % 256), 128, (uchar)(r % 256));
        }
    }

    Mat salida = mezclarCanales(frame, 0.0);
    TEST_ASSERT(salida.type() == CV_8UC1, "Tipo de salida de mezclarCanales debe ser CV_8UC1");
    
    vector<Mat> canales;
    split(frame, canales);
    Mat diff;
    absdiff(salida, canales[0], diff);
    TEST_ASSERT(countNonZero(diff) == 0, "Para α=0 la salida debe coincidir exactamente con el canal B");
    return true;
}

// Test 5: α = 1 muestra exactamente el canal R en escala de grises
bool test_alfa_uno() {
    Mat frame(50, 50, CV_8UC3);
    for (int r = 0; r < frame.rows; ++r) {
        for (int c = 0; c < frame.cols; ++c) {
            frame.at<Vec3b>(r, c) = Vec3b((uchar)(c % 256), 128, (uchar)(r % 256));
        }
    }

    Mat salida = mezclarCanales(frame, 1.0);
    TEST_ASSERT(salida.type() == CV_8UC1, "Tipo de salida de mezclarCanales debe ser CV_8UC1");

    vector<Mat> canales;
    split(frame, canales);
    Mat diff;
    absdiff(salida, canales[2], diff);
    TEST_ASSERT(countNonZero(diff) == 0, "Para α=1 la salida debe coincidir exactamente con el canal R");
    return true;
}

// Test 6: α = 0.5 produce el promedio de ambos canales
bool test_alfa_medio() {
    Mat frame(20, 20, CV_8UC3, Scalar(100, 50, 200)); // B=100, G=50, R=200
    Mat salida = mezclarCanales(frame, 0.5);

    uchar esperado = (uchar)std::round(0.5 * 100 + 0.5 * 200); // 150
    uchar obtenido = salida.at<uchar>(10, 10);
    TEST_ASSERT(std::abs((int)obtenido - (int)esperado) <= 1,
                "Para α=0.5 el valor debe ser el promedio de B y R");
    return true;
}

// Test 7: Dimensiones y tipo de la máscara β
bool test_mascara_beta() {
    Mat mascaraBinaria = Mat::zeros(80, 120, CV_8UC1);
    rectangle(mascaraBinaria, Rect(20, 20, 40, 40), Scalar(255), -1);

    Mat beta = mascaraBeta(mascaraBinaria, 3, 1.0);
    TEST_ASSERT(beta.size() == mascaraBinaria.size(), "Dimensiones de β incompatibles con máscara");
    TEST_ASSERT(beta.type() == CV_32FC3, "β debe ser de tipo CV_32FC3");

    double minVal, maxVal;
    minMaxLoc(beta.reshape(1), &minVal, &maxVal);
    TEST_ASSERT(minVal >= 0.0 && maxVal <= 1.0, "Los valores de β deben estar normalizados en [0.0, 1.0]");

    // Centro del rectángulo debe tener β = 1.0 (o muy próximo tras suavizado)
    Vec3f centro = beta.at<Vec3f>(40, 40);
    TEST_ASSERT(centro[0] > 0.95f && centro[1] > 0.95f && centro[2] > 0.95f,
                "El valor interior de la máscara debe aproximarse a 1.0");

    // Esquina exterior debe tener β = 0.0
    Vec3f exterior = beta.at<Vec3f>(5, 5);
    TEST_ASSERT(exterior[0] < 0.01f && exterior[1] < 0.01f && exterior[2] < 0.01f,
                "El valor exterior de la máscara debe aproximarse a 0.0");
    return true;
}

// Test 8: Rango de píxeles resultante [0, 255] sin desbordamiento
bool test_rango_pixeles() {
    Mat base(50, 50, CV_8UC3, Scalar(255, 255, 255));
    Mat textura(50, 50, CV_8UC3, Scalar(255, 255, 255));
    Mat beta(50, 50, CV_32FC3, Scalar(0.7f, 0.7f, 0.7f));

    Mat salida = fusionarTextura(base, textura, beta);
    double minVal, maxVal;
    minMaxLoc(salida.reshape(1), &minVal, &maxVal);
    TEST_ASSERT(minVal >= 0 && maxVal <= 255, "Píxeles fuera de rango en fusión con saturación alta");

    // Caso de negros
    Mat baseNegra(50, 50, CV_8UC3, Scalar(0, 0, 0));
    Mat texturaNegra(50, 50, CV_8UC3, Scalar(0, 0, 0));
    Mat salidaNegra = fusionarTextura(baseNegra, texturaNegra, beta);
    minMaxLoc(salidaNegra.reshape(1), &minVal, &maxVal);
    TEST_ASSERT(minVal == 0 && maxVal == 0, "Píxeles negros alterados en fusión");
    return true;
}

// Test 9: Validación de excepciones ante entradas inválidas
bool test_excepciones_entradas() {
    Mat vacio;
    Mat correcto(50, 50, CV_8UC3, Scalar(1, 1, 1));
    Mat correctoBeta(50, 50, CV_32FC3, Scalar(0.5, 0.5, 0.5));

    bool captoVacio = false;
    try {
        fusionarTextura(vacio, correcto, correctoBeta);
    } catch (const invalid_argument &) {
        captoVacio = true;
    }
    TEST_ASSERT(captoVacio, "Debe lanzar invalid_argument ante frame vacío");

    bool captoDimensiones = false;
    Mat texturaDistinta(30, 30, CV_8UC3, Scalar(1, 1, 1));
    try {
        fusionarTextura(correcto, texturaDistinta, correctoBeta);
    } catch (const invalid_argument &) {
        captoDimensiones = true;
    }
    TEST_ASSERT(captoDimensiones, "Debe lanzar invalid_argument ante dimensiones incompatibles");

    bool captoAlfaInvalido = false;
    try {
        mezclarCanales(correcto, 1.5);
    } catch (const invalid_argument &) {
        captoAlfaInvalido = true;
    }
    TEST_ASSERT(captoAlfaInvalido, "Debe lanzar invalid_argument ante α > 1.0");

    return true;
}

// Test 10: Validación del lienzo docente de 8 vistas
bool test_lienzo_docente() {
    Mat frame(120, 160, CV_8UC3, Scalar(60, 120, 180));
    Mat lienzo, morf;
    Mat elemento = getStructuringElement(MORPH_CROSS, Size(3, 3));

    lienzoBordes(frame, 50.0, 130, elemento, lienzo, morf);
    TEST_ASSERT(lienzo.cols == frame.cols * 4, "Ancho del lienzo debe ser 4 * cols");
    TEST_ASSERT(lienzo.rows == frame.rows * 2, "Alto del lienzo debe ser 2 * rows");
    TEST_ASSERT(lienzo.type() == CV_8UC3, "Lienzo debe ser CV_8UC3");
    TEST_ASSERT(!morf.empty(), "Salida de morfología no debe ser vacía");
    return true;
}

int main(int argc, char **argv) {
    string testId = (argc > 1) ? argv[1] : "ALL";

    vector<pair<string, bool(*)()>> tests = {
        {"T01_BETA_CERO", test_beta_cero},
        {"T02_BETA_UNO", test_beta_uno},
        {"T03_BETA_MEDIO", test_beta_medio},
        {"T04_ALFA_CERO", test_alfa_cero},
        {"T05_ALFA_UNO", test_alfa_uno},
        {"T06_ALFA_MEDIO", test_alfa_medio},
        {"T07_MASCARA_BETA", test_mascara_beta},
        {"T08_RANGO_PIXELES", test_rango_pixeles},
        {"T09_EXCEPCIONES", test_excepciones_entradas},
        {"T10_LIENZO_DOCENTE", test_lienzo_docente}
    };

    int pasados = 0;
    int total = 0;

    cout << "=====================================================" << endl;
    cout << "  SUITE DE PRUEBAS AUTOMÁTICAS - PARTE 1 (C++ / OpenCV)" << endl;
    cout << "=====================================================" << endl;

    for (const auto &t : tests) {
        if (testId == "ALL" || testId == t.first) {
            total++;
            cout << "[RUN ] " << t.first << " ... " << flush;
            if (t.second()) {
                cout << "[PASS]" << endl;
                pasados++;
            } else {
                cout << "[FAIL]" << endl;
            }
        }
    }

    cout << "-----------------------------------------------------" << endl;
    cout << "Resumen: " << pasados << "/" << total << " pruebas superadas." << endl;
    cout << "=====================================================" << endl;

    return (pasados == total) ? 0 : 1;
}
