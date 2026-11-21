// EcoBoceto.cpp
// Implementación del efecto: boceto de cada fotograma (filtros espaciales) y eco temporal de los bocetos.

#include "EcoBoceto.hpp"

#include <algorithm> // std::clamp, std::min
#include <cmath>     // exp

const int MAX_CAPAS = 9;
const int MAX_SEPARACION = 10;   // búfer máximo: (9 - 1) * 10 + 1 = 81 fotogramas
const double RAZON_DOG = 1.6;    // sigma ancha / sigma estrecha: con 1,6 el DoG aproxima al LoG (Marr y Hildreth, 1980)
const double SIGMA_COLOR = 30;   // bilateral: diferencias de gris menores que ~30 se suavizan, las mayores (bordes) se respetan
const double GANANCIA_TRAZO = 50; // oscuridad por nivel de respuesta: con tau = 1, una respuesta de -6 ya es trazo negro

// Los trackbars pueden entregar valores fuera de rango: se corrigen antes de usarlos.
void EcoBoceto::normalizarParametros(){
    capas = std::clamp(capas, 1, MAX_CAPAS);
    separacion = std::clamp(separacion, 1, MAX_SEPARACION);
    pesoActual = std::clamp(pesoActual, 0, 100);
    clahe = std::clamp(clahe, 0, 40);
    mediana = std::clamp(mediana, 1, 15) | 1;          // ventana impar
    bilateral = std::clamp(bilateral, 0, 25);
    morfologia = std::clamp(morfologia, 1, 15) | 1;
    kernelPropio = std::clamp(kernelPropio, 3, 31) | 1;
    umbralTrazo = std::clamp(umbralTrazo, 0, 50);
    color = std::clamp(color, 0, 100);
}

// Preset de referencia (vídeo de Fernanfloo): 5 capas cada 2 fotogramas, pesos iguales de 1/5, sin boceto.
void EcoBoceto::presetReferencia(){
    capas = 5;
    separacion = 2;
    pesoActual = 20;
    boceto = false;
    efectoActivo = true;
}

// Fotogramas que hay que recordar para llegar a la capa más antigua: t, t - Delta, ..., t - (N - 1) * Delta.
int EcoBoceto::capacidadBuffer() const{
    return (std::clamp(capas, 1, MAX_CAPAS) - 1) * std::clamp(separacion, 1, MAX_SEPARACION) + 1;
}

// Pesos de las capas k = 0 (actual) .. disponibles - 1:
//   w_0 = alfa,  w_k = (1 - alfa) / (N - 1)  para los ecos.
// Al inicio del vídeo todavía faltan las capas más antiguas: se reparte su peso dividiendo entre la suma de las
// disponibles, así la suma sigue valiendo 1 y el fondo no se oscurece.
vector<double> EcoBoceto::pesos(int disponibles) const{
    int n = std::clamp(capas, 1, MAX_CAPAS);
    disponibles = std::clamp(disponibles, 1, n);
    double alfa = std::clamp(pesoActual, 0, 100) / 100.0;
    vector<double> w(disponibles, n == 1 ? 1.0 : (1.0 - alfa) / (n - 1));
    w[0] = n == 1 ? 1.0 : alfa;

    double suma = 0;
    for(double v : w){
        suma += v;
    }
    if(suma <= 0){ // alfa = 0 y todavía sin ecos: solo queda el fotograma actual
        std::fill(w.begin(), w.end(), 0.0);
        w[0] = 1.0;
        return w;
    }
    for(double &v : w){
        v /= suma;
    }
    return w;
}

// Kernel propio: diferencia de gaussianas (DoG) de tamaño k x k.
//   h(x, y) = G1(x, y) - G2(x, y),  G(x, y) = exp(-(x^2 + y^2) / (2 sigma^2)) normalizada para sumar 1
//   sigma2 = (k - 1) / 6  (3 sigma2 llegan al borde de la ventana),  sigma1 = sigma2 / 1,6
// Como cada gaussiana suma 1, h suma 0: en una zona plana la respuesta es 0 y solo responde a los cambios (bordes).
// Es un filtro pasa banda: quita el nivel medio (como una derivada) y atenúa el ruido fino (como un suavizado).
Mat EcoBoceto::kernelDoG(int k){
    k = std::clamp(k, 3, 31) | 1;
    int r = k / 2;
    double sigma2 = (k - 1) / 6.0, sigma1 = sigma2 / RAZON_DOG;
    Mat g1(k, k, CV_64F), g2(k, k, CV_64F);
    for(int y = -r; y <= r; y++){
        for(int x = -r; x <= r; x++){
            g1.at<double>(y + r, x + r) = exp(-(x * x + y * y) / (2 * sigma1 * sigma1));
            g2.at<double>(y + r, x + r) = exp(-(x * x + y * y) / (2 * sigma2 * sigma2));
        }
    }
    Mat h = g1 / sum(g1)[0] - g2 / sum(g2)[0];
    h.convertTo(h, CV_32F);
    return h;
}

// Boceto de un fotograma: 4 filtros de preprocesamiento, el kernel propio y la composición con el papel.
Mat EcoBoceto::bocetar(const Mat &frame){
    normalizarParametros();
    cvtColor(frame, gris, COLOR_BGR2GRAY);

    // Un filtro desactivado copia su entrada (copyTo, no "="): si dos etapas compartieran memoria, al reactivar
    // el bilateral su entrada y su salida serían la misma imagen, y OpenCV no lo admite.
    // 1) CLAHE (Ejemplo 5): iguala el contraste local, para que los trazos no dependan de la iluminación.
    if(clahe > 0){
        createCLAHE(clahe / 10.0, Size(8, 8))->apply(gris, ecualizada);
    }else{
        gris.copyTo(ecualizada);
    }
    // 2) Mediana (Ejemplo 5): quita el ruido impulsivo, que el kernel de bordes convertiría en puntos sueltos.
    if(mediana > 1){
        medianBlur(ecualizada, sinImpulsos, mediana);
    }else{
        ecualizada.copyTo(sinImpulsos);
    }
    // 3) Bilateral: suaviza texturas suaves (diferencias < SIGMA_COLOR) y respeta los contornos fuertes.
    //    sigma espacial = d / 3, la misma relación que usa OpenCV (radio = 1,5 sigma).
    if(bilateral > 0){
        bilateralFilter(sinImpulsos, suavizada, bilateral, SIGMA_COLOR, bilateral / 3.0);
    }else{
        sinImpulsos.copyTo(suavizada);
    }

    // Filtro propio: E = h * I con el kernel DoG (filter2D). E < 0 en el lado oscuro de cada borde.
    filter2D(suavizada, respuesta, CV_32F, kernelDoG(kernelPropio));

    // Trazo (manipulación de píxeles): oscuridad D = min(255, GANANCIA * max(0, -E - tau)).
    Mat negativa;
    respuesta.convertTo(negativa, CV_32F, -1.0, -umbralTrazo);
    threshold(negativa, negativa, 0, 0, THRESH_TOZERO);
    negativa.convertTo(trazos, CV_8U, GANANCIA_TRAZO); // convertTo satura a 0..255

    // 4) Morfología (Ejemplo 7): la dilatación ensancha el trazo (grosor del lápiz).
    if(morfologia > 1){
        morphologyEx(trazos, trazos, MORPH_DILATE, getStructuringElement(MORPH_ELLIPSE, Size(morfologia, morfologia)));
    }

    // Papel P = NOT D (trazo negro sobre blanco). Base B = c * I + (1 - c) * 255. Boceto = B * P / 255
    // (multiplicar oscurece como el grafito: P = 0 da negro y P = 255 deja la base).
    Mat papel, papel3, base;
    bitwise_not(trazos, papel);
    cvtColor(papel, papel3, COLOR_GRAY2BGR);
    double c = color / 100.0;
    frame.convertTo(base, CV_8UC3, c, 255.0 * (1.0 - c));
    multiply(base, papel3, bocetoActual, 1.0 / 255);
    return bocetoActual;
}

// Un fotograma de salida: se guarda la capa actual y se suman las N capas separadas Delta fotogramas.
Mat EcoBoceto::procesar(const Mat &frame){
    if(frame.empty() || frame.type() != CV_8UC3){
        return Mat();
    }
    normalizarParametros();
    if(!efectoActivo){
        buffer.clear();
        return frame.clone();
    }

    // Un búfer guarda solo un tipo de capa y un tamaño: si cambian, se empieza de nuevo.
    if(boceto != bocetoEnBuffer || (!buffer.empty() && buffer.back().size() != frame.size())){
        buffer.clear();
    }
    bocetoEnBuffer = boceto;
    buffer.push_back(boceto ? bocetar(frame).clone() : frame.clone()); // clone: el búfer no comparte memoria
    while((int)buffer.size() > capacidadBuffer()){
        buffer.pop_front();
    }

    // Capas disponibles: k tal que el fotograma t - k * Delta ya está en el búfer.
    int disponibles = std::min(capas, ((int)buffer.size() - 1) / separacion + 1);
    vector<double> w = pesos(disponibles);

    // Suma ponderada en coma flotante y un solo redondeo final a 8 bits.
    Mat acumulado, salida;
    buffer.back().convertTo(acumulado, CV_32FC3, w[0]);
    for(int k = 1; k < disponibles; k++){
        const Mat &capa = buffer[buffer.size() - 1 - k * separacion];
        addWeighted(acumulado, 1.0, capa, w[k], 0.0, acumulado, CV_32F);
    }
    acumulado.convertTo(salida, CV_8UC3);
    return salida;
}
