// EcoBoceto.hpp
// Efecto del proyecto integrador (Parte I): eco temporal de fotogramas completos + boceto con un kernel propio.
//   Eco:    O(t) = sum_k w_k * S(t - k*Delta),  k = 0..N-1,  sum_k w_k = 1
//   Boceto: S = (base de color) * (papel con trazos); los trazos salen de un kernel DoG aplicado con filter2D
// Pipeline dual (Etapa 2): el mismo código se compila dos veces, con cv::Mat (CPU) y con cv::UMat (T-API, que
// ejecuta cada función en OpenCL si está activo y si OpenCV tiene una versión OpenCL de esa función).
// Solo usa core e imgproc (sin ventanas), para poder reutilizarlo en la app de Android.
#pragma once

#include <array>  // perfil por etapa
#include <deque>  // búfer circular de capas
#include <vector> // pesos

#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

using namespace std;
using namespace cv;

// Parámetros del efecto. Los dos pipelines heredan de aquí: así CPU y OpenCL procesan con los mismos valores.
struct ParametrosEco{
    // Eco temporal. Los valores iniciales son la referencia: 5 capas separadas 2 fotogramas, pesos iguales.
    int capas = 5;          // N: fotograma actual + (N - 1) ecos (1..9)
    int separacion = 2;     // Delta: fotogramas entre una capa y la siguiente (1..10)
    int pesoActual = 20;    // alfa (%): peso del fotograma actual; el resto se reparte por igual entre los ecos
    bool efectoActivo = true;   // false: se muestra el vídeo original
    bool boceto = true;         // true: estela de bocetos; false: estela de los fotogramas originales

    // Filtros del boceto. Con el valor mínimo cada filtro queda desactivado.
    int clahe = 20;         // 1) ecualización CLAHE: límite de recorte x10 (0 = sin filtro)
    int mediana = 5;        // 2) mediana: ventana impar (1 = sin filtro)
    int bilateral = 9;      // 3) bilateral: diámetro d de la ventana (0 = sin filtro)
    int morfologia = 3;     // 4) dilatación del trazo: tamaño del elemento estructurante (1 = sin filtro)
    int kernelPropio = 11;  // filtro propio: tamaño k del kernel DoG (impar, 3..31)
    int umbralTrazo = 1;    // tau: respuesta mínima del DoG (niveles de gris) para dibujar trazo
    int pesoDoG = 10;       // g x 10: peso del kernel propio (h' = g h); 10 = g 1,0, el comportamiento original
    int color = 0;          // % de color de la escena bajo el trazo (0 = papel blanco)

    vector<double> pesos(int disponibles) const;
    int capacidadBuffer() const;
    void presetReferencia();
    void normalizarParametros(); // los trackbars pueden entregar valores fuera de rango
    static Mat kernelDoG(int k, double peso = 1.0); // peso = g: escala los coeficientes (la suma sigue siendo 0)
};

// Etapas del perfil, en el orden en que se ejecutan dentro de procesar().
constexpr array<const char *, 9> ETAPAS = {"gris", "CLAHE", "mediana", "bilateral", "DoG", "trazo", "dilatacion",
                                           "papel", "eco"};

template<class M> // M = Mat (pipeline CPU) o UMat (pipeline OpenCL)
class EcoBocetoT : public ParametrosEco{
    public:
        // Etapas del último boceto (ventana de depuración, pruebas y comparación CPU/OpenCL etapa por etapa)
        M gris, ecualizada, sinImpulsos, suavizada, respuesta, trazos, bocetoActual;
        deque<M> buffer;        // capas guardadas: la más reciente al final (back)

        // Perfil por etapa (solo benchmark): ms acumulados. Con UMat espera a la GPU (ocl::finish) al final de cada
        // etapa, lo que impide solapar trabajo; por eso se mide en una pasada aparte, nunca junto con los FPS.
        bool perfilar = false;
        array<double, ETAPAS.size()> perfil{};

        M procesar(const M &frame);
        M bocetar(const M &frame);

    private:
        bool bocetoEnBuffer = true; // tipo de capas que hay en el búfer (no se mezclan bocetos y originales)
        double marcaAnterior = 0;
        void marcar(int etapa);
};

using EcoBoceto = EcoBocetoT<Mat>;     // pipeline CPU
using EcoBocetoOCL = EcoBocetoT<UMat>; // pipeline GPU (T-API)
