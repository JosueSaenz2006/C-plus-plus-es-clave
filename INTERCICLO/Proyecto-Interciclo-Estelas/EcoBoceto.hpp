// EcoBoceto.hpp
// Efecto del proyecto integrador (Parte I): eco temporal de fotogramas completos + boceto con un kernel propio.
//   Eco:    O(t) = sum_k w_k * S(t - k*Delta),  k = 0..N-1,  sum_k w_k = 1
//   Boceto: S = (base de color) * (papel con trazos); los trazos salen de un kernel DoG aplicado con filter2D
// Solo usa core e imgproc (sin ventanas), para poder reutilizarlo en la app de Android.
#pragma once

#include <deque>  // búfer circular de capas
#include <vector> // pesos

#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

using namespace std;
using namespace cv;

class EcoBoceto{
    public:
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
        int color = 0;          // % de color de la escena bajo el trazo (0 = papel blanco)

        // Etapas del último boceto (ventana de depuración y pruebas)
        Mat gris, ecualizada, sinImpulsos, suavizada, respuesta, trazos, bocetoActual;
        deque<Mat> buffer;      // capas guardadas: la más reciente al final (back)

        Mat procesar(const Mat &frame);
        Mat bocetar(const Mat &frame);
        vector<double> pesos(int disponibles) const;
        int capacidadBuffer() const;
        void presetReferencia();
        static Mat kernelDoG(int k);

    private:
        bool bocetoEnBuffer = true; // tipo de capas que hay en el búfer (no se mezclan bocetos y originales)
        void normalizarParametros();
};
