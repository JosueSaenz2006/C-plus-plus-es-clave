// Utilidades.cpp
// Implementación del generador de estelas. Cada función tiene una sola responsabilidad:
// calibrar el fondo, segmentar, actualizar el historial y componer.

#include "Utilidades.hpp"

#include <algorithm> // std::clamp, std::max

const int FOTOGRAMAS_FONDO = 30;           // fotogramas que se promedian para obtener el fondo (~1 s a 30 fps)
const int MAX_ESTELAS = 50;                // límite duro del buffer: la memoria nunca crece sin control
const double FRACCION_AREA_MINIMA = 0.002; // regiones menores al 0.2 % de la imagen se consideran ruido
const int DISTANCIA_EUCLIDEA = 2;          // valor de DIST_L2: en OpenCV 5 esa constante pasó al módulo geometry (OpenCV 4 no lo tiene)

GeneradorEstelas::GeneradorEstelas(){
    iniciarCalibracion(0);
}

// Empieza a calibrar: espera "fotogramasEspera" (tiempo para salir de la escena) y luego promedia FOTOGRAMAS_FONDO.
void GeneradorEstelas::iniciarCalibracion(int fotogramasEspera){
    cuentaCalibracion = std::max(0, fotogramasEspera) + FOTOGRAMAS_FONDO;
    acumulador.release();
    fondo.release();
    historial.clear(); // las estelas se calcularon con el fondo anterior
}

// Usa una imagen dada como fondo. Se suaviza igual que cada fotograma para que la resta sea justa.
void GeneradorEstelas::fijarFondo(const Mat &imagenFondo){
    CV_Assert(!imagenFondo.empty() && imagenFondo.type() == CV_8UC3);
    GaussianBlur(imagenFondo, fondo, Size(5, 5), 0);
    cuentaCalibracion = 0;
    acumulador.release();
    historial.clear();
}

// Los trackbars pueden entregar valores fuera de rango (por ejemplo, separación 0): se corrigen aquí.
void GeneradorEstelas::normalizarParametros(){
    umbral = std::clamp(umbral, 0, 255);
    tamKernel = std::clamp(tamKernel, 1, 51) | 1; // impar: el elemento estructurante queda centrado
    maxEstelas = std::clamp(maxEstelas, 0, MAX_ESTELAS);
    separacion = std::clamp(separacion, 1, 1000);
    intensidad = std::clamp(intensidad, 0, 100);
    canny = std::clamp(canny, 0, 255);
    borroso = std::clamp(borroso, 0, 30);
    difuminado = std::clamp(difuminado, 0, 30);
}

Mat GeneradorEstelas::procesar(const Mat &frame, double tiempoMs){
    // Validación: solo imágenes BGR de 8 bits, que es lo que entrega VideoCapture.
    if(frame.empty() || frame.type() != CV_8UC3){
        return Mat();
    }
    normalizarParametros();
    numeroFotograma++;

    // Suavizado gaussiano (Ejemplo 6): reduce el ruido del sensor antes de restar.
    Mat suave;
    GaussianBlur(frame, suave, Size(5, 5), 0);

    // Detección de CAMBIOS entre fotogramas consecutivos, como en el Ejemplo 5 (absdiff con el anterior).
    // Solo se calcula para compararla: marca los bordes que se movieron, no el cuerpo completo.
    if(suaveAnterior.size() != suave.size()){
        suaveAnterior = suave;
    }
    cambioFotogramas = binarizarDiferencia(suave, suaveAnterior, umbral);
    suaveAnterior = suave;

    // Si la resolución cambió, el fondo ya no sirve: se vuelve a calibrar.
    if((!fondo.empty() && fondo.size() != frame.size()) || (!acumulador.empty() && acumulador.size() != frame.size())){
        iniciarCalibracion(0);
    }

    if(cuentaCalibracion > 0){
        // Calibración: después de la espera se suman FOTOGRAMAS_FONDO fotogramas y se promedian.
        if(cuentaCalibracion <= FOTOGRAMAS_FONDO){
            if(acumulador.empty()){
                acumulador = Mat::zeros(frame.size(), CV_32FC3);
            }
            cv::accumulate(frame, acumulador);
        }
        cuentaCalibracion--;
        if(cuentaCalibracion == 0){
            Mat promedio;
            acumulador.convertTo(promedio, CV_8UC3, 1.0 / FOTOGRAMAS_FONDO);
            fijarFondo(promedio);
        }
        mascaraActual = Mat::zeros(frame.size(), CV_8UC1);
        bordesActuales = Mat::zeros(frame.size(), CV_8UC1);
        return frame.clone();
    }

    mascaraActual = segmentar(suave);
    actualizarHistorial(frame, tiempoMs);
    return componer(frame);
}

// Segmentación del sujeto: resta con el fondo + umbral + limpieza morfológica + bordes Canny + rellenos.
Mat GeneradorEstelas::segmentar(const Mat &frameSuave){
    // 1. Resta con el fondo de referencia (no con el fotograma anterior) y umbral.
    Mat mascara = binarizarDiferencia(frameSuave, fondo, umbral);

    // 2. Limpieza morfológica (Ejemplo 7): la apertura quita puntos sueltos.
    Mat elemento = getStructuringElement(MORPH_ELLIPSE, Size(tamKernel, tamKernel));
    morphologyEx(mascara, mascara, MORPH_OPEN, elemento);

    // 3. Bordes nuevos (Canny): bordes del fotograma que no están en el fondo y quedan cerca de lo ya detectado.
    //    Marcan el contorno y los rasgos del sujeto aunque su color se parezca al fondo (una cara frente a una pared clara).
    bordesActuales = Mat::zeros(mascara.size(), CV_8UC1);
    if(canny > 0){
        Mat grisFrame, grisFondo, bordesFondo, invertida, distancia;
        cvtColor(frameSuave, grisFrame, COLOR_BGR2GRAY);
        cvtColor(fondo, grisFondo, COLOR_BGR2GRAY);
        Canny(grisFrame, bordesActuales, canny, 2 * canny);
        Canny(grisFondo, bordesFondo, canny, 2 * canny);
        dilate(bordesFondo, bordesFondo, Mat(), Point(-1, -1), 2); // tolera que un borde del fondo se mueva 2 px
        bitwise_not(bordesFondo, bordesFondo);
        bitwise_and(bordesActuales, bordesFondo, bordesActuales);
        // Solo los bordes a menos de un décimo del ancho de la imagen del sujeto: el ruido lejano no cuenta.
        bitwise_not(mascara, invertida);
        distanceTransform(invertida, distancia, DISTANCIA_EUCLIDEA, DIST_MASK_3);
        Mat cerca = distancia <= std::max(3, mascara.cols / 10);
        bitwise_and(bordesActuales, cerca, bordesActuales);
        bitwise_or(mascara, bordesActuales, mascara);
    }

    // 4. El cierre une las partes del cuerpo, y los bordes con las regiones.
    morphologyEx(mascara, mascara, MORPH_CLOSE, elemento);

    // 5. Cuerpo completo: se rellena el contorno exterior de cada región (tapa los huecos donde
    //    la ropa se parece al fondo).
    vector<vector<Point>> contornos;
    findContours(mascara, contornos, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    Mat rellena = Mat::zeros(mascara.size(), CV_8UC1);
    drawContours(rellena, contornos, -1, Scalar(255), FILLED);

    // 6. Se descartan las regiones pequeñas (ruido, objetos diminutos) según su área en píxeles.
    //    (contourArea no sirve aquí: en OpenCV 5 se movió al módulo "geometry", que OpenCV 4 no tiene.)
    Mat etiquetas, estadisticas, centroides;
    int regiones = connectedComponentsWithStats(rellena, etiquetas, estadisticas, centroides);
    double areaMinima = FRACCION_AREA_MINIMA * mascara.total();
    vector<uchar> conservar(regiones, 0); // la etiqueta 0 es el fondo: nunca se conserva
    cajaSujeto = Rect();
    for(int i = 1; i < regiones; i++){
        if(estadisticas.at<int>(i, CC_STAT_AREA) >= areaMinima){
            conservar[i] = 255;
            cajaSujeto |= Rect(estadisticas.at<int>(i, CC_STAT_LEFT), estadisticas.at<int>(i, CC_STAT_TOP),
                               estadisticas.at<int>(i, CC_STAT_WIDTH), estadisticas.at<int>(i, CC_STAT_HEIGHT));
        }
    }
    Mat sujeto(mascara.size(), CV_8UC1);
    for(int i = 0; i < etiquetas.rows; i++){
        for(int j = 0; j < etiquetas.cols; j++){
            sujeto.at<uchar>(i, j) = conservar[etiquetas.at<int>(i, j)]; // recorrido de píxeles como en los Ejemplos 2 y 3
        }
    }

    // 7. Relleno vertical: en cada columna se rellena desde lo más alto hasta lo más bajo del sujeto. En una persona
    //    de pie o sentada une el cabello con el cuerpo y tapa la cara aunque su color se confunda con la pared.
    //    Lo que se rellena de más es fondo, y mezclar fondo con fondo casi no se nota en la composición.
    if(rellenoVertical){
        for(int j = 0; j < sujeto.cols; j++){
            int arriba = -1, abajo = -1;
            for(int i = 0; i < sujeto.rows; i++){
                if(sujeto.at<uchar>(i, j) == 255){
                    if(arriba < 0){
                        arriba = i;
                    }
                    abajo = i;
                }
            }
            if(arriba >= 0){
                sujeto.col(j).rowRange(arriba, abajo + 1).setTo(255);
            }
        }
    }
    return sujeto;
}

// Guarda una silueta cada "separacion" fotogramas y descarta las que ya cumplieron su vida útil.
void GeneradorEstelas::actualizarHistorial(const Mat &frame, double tiempoMs){
    bool toca = historial.empty() || numeroFotograma - historial.back().fotograma >= separacion;
    if(maxEstelas > 0 && toca && countNonZero(mascaraActual) > 0){
        Estela estela;
        frame.copyTo(estela.silueta, mascaraActual); // solo el sujeto: el resto queda en negro (0)
        estela.mascara = mascaraActual.clone();
        estela.fotograma = numeroFotograma;
        estela.tiempoMs = tiempoMs;
        prepararEstela(estela);
        historial.push_back(estela);
    }

    // Buffer acotado: fuera las estelas más viejas que su vida útil o que exceden el máximo.
    int vidaUtil = maxEstelas * separacion;
    while(!historial.empty() &&
          ((int)historial.size() > maxEstelas || numeroFotograma - historial.front().fotograma >= vidaUtil)){
        historial.pop_front();
    }
}

// Desenfoque normalizado: promedio gaussiano que solo cuenta los píxeles del sujeto. Al dividir entre la máscara
// desenfocada, el negro de fuera no oscurece los bordes y el color se extiende un poco hacia fuera.
static Mat desenfoqueNormalizado(const Mat &silueta, const Mat &mascara, int radio){
    Size kernel(2 * radio + 1, 2 * radio + 1);
    Mat color, peso, peso3, resultado;
    silueta.convertTo(color, CV_32FC3);
    mascara.convertTo(peso, CV_32FC1, 1.0 / 255);
    GaussianBlur(color, color, kernel, 0);
    GaussianBlur(peso, peso, kernel, 0);
    peso += 1e-6; // evita dividir entre 0 lejos del sujeto
    cvtColor(peso, peso3, COLOR_GRAY2BGR);
    divide(color, peso3, color);
    color.convertTo(resultado, CV_8UC3);
    return resultado;
}

// Borroso y difuminado de una estela: se calculan una sola vez, al guardarla, y solo dentro de su recuadro.
void GeneradorEstelas::prepararEstela(Estela &estela) const{
    int radio = std::max(borroso, difuminado); // cuánto se extiende el contorno suave fuera de la silueta
    Rect imagen(0, 0, estela.mascara.cols, estela.mascara.rows);
    estela.caja = Rect(cajaSujeto.x - radio, cajaSujeto.y - radio,
                       cajaSujeto.width + 2 * radio, cajaSujeto.height + 2 * radio) & imagen;
    Mat silueta = estela.silueta(estela.caja), mascara = estela.mascara(estela.caja);

    // Opacidad: 1 dentro de la silueta y 0 fuera; con borroso o difuminado el contorno pasa de 1 a 0 poco a poco.
    mascara.convertTo(estela.opacidad, CV_32FC1, 1.0 / 255);
    estela.color = silueta.clone();
    if(radio > 0){
        GaussianBlur(estela.opacidad, estela.opacidad, Size(2 * radio + 1, 2 * radio + 1), 0);
        // El contorno suave necesita color también fuera de la silueta; dentro queda nítida o con su borroso.
        Mat interior = borroso > 0 ? desenfoqueNormalizado(silueta, mascara, borroso) : silueta;
        estela.color = desenfoqueNormalizado(silueta, mascara, radio);
        interior.copyTo(estela.color, mascara);
    }
}

// Transparencia lineal según la antigüedad: alfa = intensidad * (1 - edad / vidaUtil).
// La estela recién guardada vale "intensidad" y llega a 0 justo cuando se descarta.
double GeneradorEstelas::alfaEstela(const Estela &estela) const{
    double vidaUtil = std::max(1, maxEstelas * separacion);
    double edad = numeroFotograma - estela.fotograma;
    return std::clamp(intensidad / 100.0 * (1.0 - edad / vidaUtil), 0.0, 1.0);
}

// Composición: el fotograma actual es la base (fondo estable), encima las estelas y al final el sujeto actual.
Mat GeneradorEstelas::componer(const Mat &frame){
    Mat salida = frame.clone();
    if(!efectoActivo){
        return salida;
    }

    // 1. De la estela más antigua a la más reciente, para que las nuevas queden encima.
    //    Solo se modifican los píxeles donde la estela tiene opacidad (silueta y su contorno): el fondo no se duplica.
    for(const Estela &estela : historial){
        Mat zona = salida(estela.caja);
        Mat pesos = estela.opacidad * alfaEstela(estela); // opacidad final de cada píxel
        blendLinear(estela.color, zona, pesos, 1.0 - pesos, zona); // pesos*color + (1-pesos)*salida
    }

    // 2. El sujeto actual va encima de todo, nítido y opaco.
    frame.copyTo(salida, mascaraActual);
    return salida;
}

Mat binarizarDiferencia(const Mat &a, const Mat &b, int umbral){
    Mat diferencia;
    absdiff(a, b, diferencia); // |a - b| en cada canal (Ejemplo 5)

    // Se toma la mayor diferencia entre los canales B, G y R: detecta cambios de color aunque el brillo sea parecido.
    vector<Mat> canales;
    split(diferencia, canales);
    Mat mayor = canales[0];
    for(size_t c = 1; c < canales.size(); c++){
        cv::max(mayor, canales[c], mayor);
    }

    Mat binaria;
    threshold(mayor, binaria, umbral, 255, THRESH_BINARY);
    return binaria;
}
