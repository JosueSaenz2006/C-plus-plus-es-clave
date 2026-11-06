// tests/Pruebas.cpp
// Pruebas automáticas del generador de estelas. No necesitan cámara, monitor ni internet:
// todos los fotogramas se generan aquí con cv::Mat.
//   - Escena simple: fondo uniforme + rectángulo que avanza en horizontal (con ruido de sensor).
//   - Escena de demostración: fondo con textura + persona esquemática que esquiva proyectiles virtuales.
//
// Uso:  ./pruebas.bin <ruta de vision.bin> [T01..T16]
//       Sin identificador ejecuta todas y escribe pruebas_salida/reporte.md
// Código de salida: 0 = PASA, 1 = FALLA, 77 = OMITIDA (CTest la muestra como "Skipped").

#include "Utilidades.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>     // popen, pclose
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <sstream>
#include <tuple>
#include <sys/wait.h> // WIFEXITED, WEXITSTATUS

#include <opencv2/imgcodecs/imgcodecs.hpp>
#include <opencv2/videoio/videoio.hpp>

namespace fs = std::filesystem;

struct Resultado {
    int estado;       // 0 = PASA, 1 = FALLA, 77 = OMITIDA
    string esperado;
    string observado;
    string evidencia; // archivos guardados en la carpeta de la prueba
};

string rutaApp;   // ruta de vision.bin
fs::path carpeta; // carpeta de trabajo de la prueba actual (se crea vacía)

// ---------- Utilidades de las pruebas ----------

string archivo(const string &nombre){ return (carpeta / nombre).string(); }

string num(double valor, int decimales = 3){
    ostringstream texto;
    texto << fixed << setprecision(decimales) << valor;
    return texto.str();
}

// Intersección sobre unión de dos máscaras binarias.
double iou(const Mat &a, const Mat &b){
    double interseccion = countNonZero(a & b);
    double unionAB = countNonZero(a | b);
    return unionAB == 0 ? 1.0 : interseccion / unionAB;
}

// Mayor diferencia absoluta, en cualquier canal, entre a y b dentro de la máscara.
double maximaDiferencia(const Mat &a, const Mat &b, const Mat &mascara){
    Mat dif;
    absdiff(a, b, dif);
    vector<Mat> canales;
    split(dif, canales);
    double maximo = 0, m = 0;
    for(const Mat &c : canales){
        minMaxLoc(c, nullptr, &m, nullptr, nullptr, mascara);
        maximo = std::max(maximo, m);
    }
    return maximo;
}

// Diferencia absoluta media (promedio de los canales) dentro de la máscara o en toda la imagen.
double diferenciaMedia(const Mat &a, const Mat &b, const Mat &mascara = Mat()){
    Mat dif;
    absdiff(a, b, dif);
    Scalar m = mean(dif, mascara);
    return (m[0] + m[1] + m[2]) / 3.0;
}

// Ruido gaussiano reproducible (semilla fija) que simula el sensor de una cámara.
void agregarRuido(Mat &img, double sigma, uint64 semilla){
    Mat ruido(img.size(), CV_16SC3), img16;
    RNG rng(semilla);
    // Scalar::all, no escalares sueltos: en OpenCV 5.0.0 fill(…, 0, sigma) dejó basura en el 3.er canal.
    rng.fill(ruido, RNG::NORMAL, Scalar::all(0), Scalar::all(sigma));
    Scalar media, desviacion;
    meanStdDev(ruido, media, desviacion);
    for(int c = 0; c < 3; c++){ // los datos sintéticos deben ser los esperados antes de medir nada con ellos
        CV_Assert(fabs(media[c]) < 1.0 && fabs(desviacion[c] - sigma) < 1.0);
    }
    img.convertTo(img16, CV_16SC3);
    img16 += ruido;
    img16.convertTo(img, CV_8UC3); // satura a 0..255
}

// ---------- Escena simple: fondo uniforme + rectángulo (silueta conocida) ----------

const Size TAM_RECT(320, 240);
const Scalar COLOR_FONDO(90, 120, 150);
const Scalar COLOR_SUJETO(30, 30, 220);

Rect rectSujeto(int t){ return Rect(20 + 8 * t, 80, 40, 80); } // avanza 8 píxeles por fotograma

Mat escenaRect(int t, bool conSujeto){
    Mat frame(TAM_RECT, CV_8UC3, COLOR_FONDO);
    if(conSujeto){
        rectangle(frame, rectSujeto(t), COLOR_SUJETO, FILLED);
    }
    agregarRuido(frame, 4.0, 1000 + t);
    return frame;
}

Mat verdadRect(int t){
    Mat mascara = Mat::zeros(TAM_RECT, CV_8UC1);
    rectangle(mascara, rectSujeto(t), Scalar(255), FILLED);
    return mascara;
}

// Calibra con fotogramas vacíos: el mismo camino que usa la aplicación al arrancar.
void calibrarRect(GeneradorEstelas &g){
    for(int i = 1; g.cuentaCalibracion > 0; i++){
        g.procesar(escenaRect(-i, false));
    }
}

// ---------- Escena de demostración: persona esquemática que esquiva proyectiles virtuales ----------

const Size TAM_DEMO(640, 360);
const int FOTOGRAMAS_DEMO = 170; // 30 vacíos (calibración) + entrada + esquiva + quieta (las estelas se desvanecen)

Mat fondoDemo(){
    Mat fondo(TAM_DEMO, CV_8UC3);
    for(int i = 0; i < fondo.rows; i++){
        fondo.row(i).setTo(Scalar(205 - i / 6, 195 - i / 8, 175 - i / 10)); // pared con degradado
    }
    for(int x = 20; x < fondo.cols; x += 40){
        line(fondo, Point(x, 0), Point(x, 249), Scalar(165, 155, 140), 1); // juntas de la pared
    }
    rectangle(fondo, Rect(0, 250, 640, 110), Scalar(70, 90, 110), FILLED); // piso
    rectangle(fondo, Rect(40, 50, 90, 110), Scalar(60, 130, 60), FILLED);  // cuadro
    circle(fondo, Point(570, 70), 30, Scalar(40, 170, 240), FILLED);       // lámpara
    putText(fondo, "Proyecto interciclo - estelas", Point(190, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(90, 60, 40), 2);
    return fondo;
}

// Dibuja la persona del fotograma t. Con mascara = true dibuja la verdad de referencia (255) para el IoU.
void dibujarPersona(Mat &img, int t, bool mascara){
    double p = std::clamp((t - 50) / 80.0, 0.0, 1.0);    // avance de la esquiva (0 a 1)
    double x = t < 50 ? -30 + 6.5 * (t - 30)             // entra caminando desde la izquierda
                      : 100 + 440 * p * p * (3 - 2 * p); // esquiva: rápido en el centro, frena al final
    double inclinacion = -0.6 * sin(CV_PI * p);          // se inclina hacia atrás (radianes)
    double paso = t < 130 ? sin(0.5 * t) : 0.0;          // piernas al caminar; quieta al final
    Point cadera((int)x, 235);
    Point hombros = cadera + Point((int)(75 * sin(inclinacion)), (int)(-75 * cos(inclinacion)));
    Point cabeza = cadera + Point((int)(105 * sin(inclinacion)), (int)(-105 * cos(inclinacion)));
    Scalar ropa = mascara ? Scalar(255) : Scalar(140, 60, 25);    // camiseta azul
    Scalar pantalon = mascara ? Scalar(255) : Scalar(45, 40, 40); // pantalón oscuro
    Scalar piel = mascara ? Scalar(255) : Scalar(120, 160, 215);
    line(img, cadera, Point((int)(x - 22 + 15 * paso), 335), pantalon, 16);
    line(img, cadera, Point((int)(x + 22 - 15 * paso), 335), pantalon, 16);
    line(img, hombros, hombros + Point(-55, (int)(20 + 40 * sin(inclinacion))), ropa, 12); // brazos abiertos
    line(img, hombros, hombros + Point(50, 35), ropa, 12);
    line(img, cadera, hombros, ropa, 34);
    circle(img, cabeza, 21, piel, FILLED);
}

// Proyectiles virtuales que cruzan de derecha a izquierda. Son tan pequeños que la segmentación
// los descarta por área: no dejan estela.
void dibujarProyectiles(Mat &img, int t){
    const int inicio[3] = {58, 72, 88};
    const int fila[3] = {150, 118, 175};
    for(int i = 0; i < 3; i++){
        int x = 680 - 24 * (t - inicio[i]);
        if(t < inicio[i] || x < -40){
            continue;
        }
        line(img, Point(x, fila[i]), Point(x + 34, fila[i]), Scalar(80, 200, 255), 2);
        ellipse(img, Point(x, fila[i]), Size(7, 3), 0, 0, 360, Scalar(60, 230, 255), FILLED);
    }
}

Mat escenaDemo(int t, Mat *verdad = nullptr){
    static const Mat fondo = fondoDemo();
    Mat frame = fondo.clone();
    if(verdad){
        *verdad = Mat::zeros(TAM_DEMO, CV_8UC1);
    }
    if(t >= 30){
        dibujarPersona(frame, t, false);
        if(verdad){
            dibujarPersona(*verdad, t, true);
        }
    }
    dibujarProyectiles(frame, t);
    agregarRuido(frame, 2.0, 5000 + t);
    return frame;
}

// Escribe el vídeo de entrada de la demostración (MJPG en AVI). false si el códec no está disponible.
bool generarVideoDemo(const string &ruta){
    VideoWriter escritor(ruta, VideoWriter::fourcc('M', 'J', 'P', 'G'), 30, TAM_DEMO);
    if(!escritor.isOpened()){
        return false;
    }
    for(int t = 0; t < FOTOGRAMAS_DEMO; t++){
        escritor.write(escenaDemo(t));
    }
    return true;
}

// ---------- Ejecución de la aplicación real (vision.bin) ----------

// Ejecuta un comando del sistema y devuelve {código de salida, todo lo que imprimió}.
pair<int, string> ejecutar(const string &comando){
    string texto;
    char buffer[512];
    FILE *tubo = popen((comando + " 2>&1").c_str(), "r");
    if(!tubo){
        return {-1, "no se pudo ejecutar: " + comando};
    }
    while(fgets(buffer, sizeof(buffer), tubo)){
        texto += buffer;
    }
    int estado = pclose(tubo);
    return {WIFEXITED(estado) ? WEXITSTATUS(estado) : -1, texto};
}

string comillas(const string &s){ return "'" + s + "'"; }

string comandoApp(const string &argumentos){ return "timeout 120 " + comillas(rutaApp) + " " + argumentos; }

int fotogramasProcesados(const string &texto){
    const string marca = "Fotogramas procesados: ";
    size_t pos = texto.find(marca);
    return pos == string::npos ? -1 : atoi(texto.c_str() + pos + marca.size());
}

string lineaError(const string &texto){
    istringstream lineas(texto);
    string linea;
    while(getline(lineas, linea)){
        if(linea.rfind("ERROR:", 0) == 0){ // mensajes de vision.bin (OpenCV imprime los suyos como "[ERROR:...]")
            return "\"" + linea + "\"";
        }
    }
    return "(sin mensaje de error)";
}

const Resultado SIN_CODEC = {77, "escribir un video MJPG", "el codec MJPG no esta disponible en este OpenCV", ""};

// ---------- Pruebas ----------

Resultado T01(){
    GeneradorEstelas g;
    calibrarRect(g);
    Mat salida;
    for(int t = 0; t < 10; t++){
        salida = g.procesar(escenaRect(t, true));
    }
    imwrite(archivo("T01_salida.png"), salida);
    bool ok = salida.size() == TAM_RECT && salida.type() == CV_8UC3;
    return {ok ? 0 : 1, "sin excepciones; salida 320x240 CV_8UC3",
            "sin excepciones; salida " + to_string(salida.cols) + "x" + to_string(salida.rows) +
                (salida.type() == CV_8UC3 ? " CV_8UC3" : " de otro tipo"),
            "T01_salida.png"};
}

Resultado T02(){
    // a) Rectángulo sobre fondo uniforme con ruido
    GeneradorEstelas g;
    calibrarRect(g);
    double peorRect = 1.0;
    for(int t = 0; t < 30; t++){
        g.procesar(escenaRect(t, true));
        peorRect = std::min(peorRect, iou(g.mascaraActual, verdadRect(t)));
    }

    // b) Persona esquemática (brazos y piernas delgados) sobre fondo con textura
    GeneradorEstelas gd;
    double peorPersona = 1.0, sumaPersona = 0;
    int n = 0;
    Mat verdad, evidencia;
    for(int t = 0; t < FOTOGRAMAS_DEMO; t++){
        gd.procesar(escenaDemo(t, &verdad));
        if(t < 50){
            continue; // desde t = 50 la persona está completa dentro de la imagen
        }
        double valor = iou(gd.mascaraActual, verdad);
        peorPersona = std::min(peorPersona, valor);
        sumaPersona += valor;
        n++;
        if(t == 100){ // verde = acierto, rojo = falta (no detectado), azul = sobra (falso positivo)
            Mat noVerdad = ~verdad, noMascara = ~gd.mascaraActual;
            evidencia = Mat::zeros(TAM_DEMO, CV_8UC3);
            evidencia.setTo(Scalar(0, 255, 0), verdad & gd.mascaraActual);
            evidencia.setTo(Scalar(0, 0, 255), verdad & noMascara);
            evidencia.setTo(Scalar(255, 0, 0), noVerdad & gd.mascaraActual);
        }
    }
    imwrite(archivo("T02_persona_t100.png"), evidencia);
    bool ok = peorRect >= 0.90 && peorPersona >= 0.85;
    return {ok ? 0 : 1, "IoU mínimo >= 0.90 (rectángulo, 30 fotogramas) y >= 0.85 (persona, 120 fotogramas)",
            "IoU mínimo rectángulo = " + num(peorRect) + "; persona = " + num(peorPersona) + " (media " + num(sumaPersona / n) + ")",
            "T02_persona_t100.png (verde acierto, rojo falta, azul sobra)"};
}

Resultado T03(){
    GeneradorEstelas g;
    calibrarRect(g);
    double errorFondo = diferenciaMedia(g.fondo, Mat(TAM_RECT, CV_8UC3, COLOR_FONDO));
    int pixelesSujeto = 0, pixelesCambio = 0;
    for(int t = 0; t < 30; t++){
        g.procesar(escenaRect(100 + t, false)); // misma escena vacía, ruido nuevo en cada fotograma
        pixelesSujeto += countNonZero(g.mascaraActual);
        pixelesCambio += countNonZero(g.cambioFotogramas);
    }
    bool ok = pixelesSujeto == 0 && g.historial.empty();
    return {ok ? 0 : 1, "0 píxeles de sujeto y 0 estelas en 30 fotogramas sin cambios (ruido sigma = 4)",
            "píxeles de sujeto = " + to_string(pixelesSujeto) + "; estelas = " + to_string(g.historial.size()) +
                "; píxeles de cambio entre fotogramas = " + to_string(pixelesCambio) +
                "; error medio del fondo calibrado = " + num(errorFondo, 2) + " niveles",
            ""};
}

Resultado T04(){
    string observado;
    bool ok = true;
    for(int sep : {1, 3}){
        GeneradorEstelas g;
        g.maxEstelas = 5;
        g.separacion = sep;
        calibrarRect(g);
        size_t maximo = 0;
        for(int t = 0; t < 30; t++){
            g.procesar(escenaRect(t, true));
            maximo = std::max(maximo, g.historial.size());
        }
        string distancias;
        bool distanciasOk = true;
        for(size_t i = 1; i < g.historial.size(); i++){
            int d = g.historial[i].fotograma - g.historial[i - 1].fotograma;
            distancias += (i > 1 ? "," : "") + to_string(d);
            distanciasOk = distanciasOk && d == sep;
        }
        ok = ok && maximo <= 5 && g.historial.size() == 5 && distanciasOk;
        observado += "separación " + to_string(sep) + ": máximo " + to_string(maximo) + ", final " +
                     to_string(g.historial.size()) + ", distancias [" + distancias + "]; ";
    }
    return {ok ? 0 : 1, "máximo 5 estelas en 30 fotogramas; al final 5; distancia entre estelas = separación", observado, ""};
}

Resultado T05(){
    GeneradorEstelas g;
    g.maxEstelas = 4;
    g.separacion = 6; // 6 fotogramas x 8 px = 48 px entre siluetas de 40 px: no se solapan
    g.intensidad = 80;
    g.borroso = 0;    // aquí se mide solo la ley de transparencia (el borroso y el difuminado se prueban en T15)
    g.difuminado = 0;
    calibrarRect(g);
    int base = g.numeroFotograma;
    Mat frame, salida;
    for(int t = 0; t <= 24; t++){
        frame = escenaRect(t, true);
        salida = g.procesar(frame);
    }

    bool ok = g.historial.size() == 4;
    double alfaAnterior = 2.0;
    string observado;
    for(int i = (int)g.historial.size() - 1; i >= 0; i--){ // de la más reciente a la más antigua
        const Estela &e = g.historial[i];
        int edad = g.numeroFotograma - e.fotograma;
        double alfa = g.alfaEstela(e);
        ok = ok && alfa < alfaAnterior && alfa > 0.0 && alfa <= 0.8;
        alfaAnterior = alfa;
        observado += "edad " + to_string(edad) + ": alfa " + num(alfa, 2);
        if(edad > 0){ // la estela de edad 0 queda debajo del sujeto actual
            // alfa medido en la imagen (canal verde): (salida - fondo) / (sujeto - fondo)
            Rect r = rectSujeto(e.fotograma - base - 1);
            Rect parche(r.x + 12, r.y + 25, 16, 30);
            double medido = (mean(salida(parche))[1] - mean(frame(parche))[1]) / (COLOR_SUJETO[1] - COLOR_FONDO[1]);
            ok = ok && fabs(medido - alfa) <= 0.05;
            observado += ", medido " + num(medido, 2);
        }
        observado += "; ";
    }
    imwrite(archivo("T05_composicion.png"), salida);
    return {ok ? 0 : 1, "4 estelas; alfa decreciente con la edad dentro de (0, 0.80]; alfa medido en la imagen = teórico +- 0.05",
            observado, "T05_composicion.png"};
}

Resultado T06(){
    GeneradorEstelas g;
    g.maxEstelas = 4;
    g.separacion = 6;
    g.intensidad = 80;
    calibrarRect(g);
    int base = g.numeroFotograma;
    Mat frame, salida;
    for(int t = 0; t <= 24; t++){
        frame = escenaRect(t, true);
        salida = g.procesar(frame);
    }

    // Fondo = todo lo que no cubre ninguna silueta (actual ni estelas, con su contorno difuminado).
    Mat ocupado = g.mascaraActual.clone();
    for(const Estela &e : g.historial){
        Mat zona = ocupado(e.caja);
        zona.setTo(255, e.opacidad > 0);
    }
    Mat libre = ~ocupado;
    double maxDif = maximaDiferencia(salida, frame, libre);
    int pixelesLibres = countNonZero(libre);

    // Contraejemplo: mezclar fotogramas COMPLETOS (lo que no se debe hacer) altera el fondo porque promedia el ruido.
    Mat ingenuo = frame.clone();
    for(const Estela &e : g.historial){
        double alfa = g.alfaEstela(e);
        addWeighted(escenaRect(e.fotograma - base - 1, true), alfa, ingenuo, 1 - alfa, 0, ingenuo);
    }
    double difIngenuo = diferenciaMedia(ingenuo, frame, libre);

    bool ok = maxDif == 0 && pixelesLibres > 0.5 * frame.total();
    return {ok ? 0 : 1, "diferencia máxima 0 entre salida y entrada fuera de las siluetas y de su contorno difuminado",
            "diferencia máxima = " + num(maxDif, 0) + " niveles en " + to_string(pixelesLibres) +
                " píxeles de fondo; contraejemplo (mezclar fotogramas completos): diferencia media = " + num(difIngenuo, 2) + " niveles",
            ""};
}

Resultado T07(){
    GeneradorEstelas g;
    g.maxEstelas = 6;
    g.separacion = 1;   // peor caso: estelas pegadas al sujeto...
    g.intensidad = 100; // ...y casi opacas
    calibrarRect(g);
    Mat frame, salida;
    for(int t = 0; t <= 20; t++){
        frame = escenaRect(t, true);
        salida = g.procesar(frame);
    }
    Mat interior; // sujeto sin sus bordes (el suavizado los vuelve ambiguos)
    erode(verdadRect(20), interior, getStructuringElement(MORPH_RECT, Size(7, 7)));
    int solape = 0;
    for(const Estela &e : g.historial){
        if(e.fotograma != g.numeroFotograma){
            solape += countNonZero(e.mascara & interior);
        }
    }
    double maxDif = maximaDiferencia(salida, frame, interior);
    imwrite(archivo("T07_sujeto_actual.png"), salida);
    bool ok = maxDif == 0 && solape > 0;
    return {ok ? 0 : 1, "dentro del sujeto actual la salida es idéntica a la entrada (diferencia 0) aunque haya estelas debajo",
            "diferencia máxima = " + num(maxDif, 0) + " niveles en " + to_string(countNonZero(interior)) +
                " píxeles; píxeles de estelas anteriores bajo el sujeto = " + to_string(solape),
            "T07_sujeto_actual.png"};
}

Resultado T08(){
    struct Caso { int umbral, kernel, estelas, separacion, intensidad; bool efecto; int borroso = 5, difuminado = 10, canny = 30; bool relleno = false; };
    vector<Caso> casos = {
        {-10, 7, 6, 6, 70, true}, {0, 7, 6, 6, 70, true}, {255, 7, 6, 6, 70, true}, {999, 7, 6, 6, 70, true},
        {35, -1, 6, 6, 70, true}, {35, 0, 6, 6, 70, true}, {35, 2, 6, 6, 70, true}, {35, 31, 6, 6, 70, true},
        {35, 999, 6, 6, 70, true}, {35, 7, -5, 6, 70, true}, {35, 7, 0, 6, 70, true}, {35, 7, 1, 6, 70, true},
        {35, 7, 1000, 6, 70, true}, {35, 7, 6, -3, 70, true}, {35, 7, 6, 0, 70, true}, {35, 7, 6, 1000, 70, true},
        {35, 7, 6, 6, -50, true}, {35, 7, 6, 6, 0, true}, {35, 7, 6, 6, 100, true}, {35, 7, 6, 6, 500, true},
        {35, 7, 6, 6, 70, false}, {35, 7, 6, 6, 70, true, -5, -5}, {35, 7, 6, 6, 70, true, 0, 0},
        {35, 7, 6, 6, 70, true, 30, 0}, {35, 7, 6, 6, 70, true, 0, 30}, {35, 7, 6, 6, 70, true, 999, 999},
        {35, 7, 6, 6, 70, true, 5, 10, -5}, {35, 7, 6, 6, 70, true, 5, 10, 0}, {35, 7, 6, 6, 70, true, 5, 10, 1},
        {35, 7, 6, 6, 70, true, 5, 10, 255}, {35, 7, 6, 6, 70, true, 5, 10, 999}, {35, 7, 6, 6, 70, true, 5, 10, 30, true},
        {0, 0, 0, 0, 0, true, 0, 0, 0, true}, {255, 31, 20, 30, 100, true, 30, 30, 100, true},
        {-999, -999, -999, -999, -999, false, -999, -999, -999, false}, {999, 999, 999, 999, 999, true, 999, 999, 999, true},
    };
    int fallos = 0;
    for(const Caso &c : casos){
        GeneradorEstelas g;
        g.umbral = c.umbral;
        g.tamKernel = c.kernel;
        g.maxEstelas = c.estelas;
        g.separacion = c.separacion;
        g.intensidad = c.intensidad;
        g.efectoActivo = c.efecto;
        g.borroso = c.borroso;
        g.difuminado = c.difuminado;
        g.canny = c.canny;
        g.rellenoVertical = c.relleno;
        calibrarRect(g);
        for(int t = 0; t < 12; t++){
            Mat salida = g.procesar(escenaRect(t, true));
            bool tamanoOk = salida.size() == TAM_RECT && salida.type() == CV_8UC3;
            bool bufferOk = (int)g.historial.size() <= std::clamp(c.estelas, 0, 50);
            fallos += !(tamanoOk && bufferOk);
        }
    }

    // Entradas no válidas o raras: vacía, gris, flotante, 1x1, 2x3 y cambios de resolución a mitad del vídeo.
    GeneradorEstelas g;
    g.rellenoVertical = true; // también el relleno con tamaños extremos
    int rarasOk = 0;
    rarasOk += g.procesar(Mat()).empty();
    rarasOk += g.procesar(Mat(TAM_RECT, CV_8UC1, Scalar(9))).empty();
    rarasOk += g.procesar(Mat(TAM_RECT, CV_32FC3, Scalar(0.5, 0.5, 0.5))).empty();
    for(Size tam : {Size(1, 1), Size(2, 3), Size(160, 120), TAM_RECT}){ // cada cambio obliga a recalibrar
        Mat salida, reducido;
        for(int t = 0; t < 40; t++){
            resize(escenaRect(t, t >= 32), reducido, tam, 0, 0, INTER_NEAREST);
            salida = g.procesar(reducido);
        }
        rarasOk += salida.size() == tam;
    }
    bool ok = fallos == 0 && rarasOk == 7;
    return {ok ? 0 : 1, to_string(casos.size()) + " combinaciones extremas x 12 fotogramas y 7 entradas raras, sin excepciones ni tamaños incorrectos",
            "comprobaciones fallidas = " + to_string(fallos) + "; entradas raras correctas = " + to_string(rarasOk) + "/7", ""};
}

Resultado T09(){
    // Índice 99: no existe en ningún equipo normal, así la prueba no depende de si hay webcam conectada.
    auto [codigo, texto] = ejecutar(comandoApp("99 --sin-ventanas"));
    bool ok = codigo == 1 && texto.find("No se pudo abrir la cámara 99") != string::npos;
    return {ok ? 0 : 1, "código de salida 1 y mensaje 'No se pudo abrir la cámara 99' (sin bloqueo ni cierre abrupto)",
            "código de salida " + to_string(codigo) + "; " + lineaError(texto), ""};
}

Resultado T10(){
    auto [codigo, texto] = ejecutar(comandoApp(comillas(archivo("no_existe.mp4")) + " --sin-ventanas"));
    bool ok = codigo == 1 && texto.find("no existe") != string::npos;
    return {ok ? 0 : 1, "código de salida 1 y mensaje 'el archivo de vídeo no existe'",
            "código de salida " + to_string(codigo) + "; " + lineaError(texto), ""};
}

Resultado T11(){
    string entrada = archivo("demo_entrada.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto inicio = chrono::steady_clock::now();
    auto [codigo, texto] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas"));
    double segundos = chrono::duration<double>(chrono::steady_clock::now() - inicio).count();
    int procesados = fotogramasProcesados(texto);
    bool ok = codigo == 0 && procesados == FOTOGRAMAS_DEMO;
    return {ok ? 0 : 1, "código 0 y " + to_string(FOTOGRAMAS_DEMO) + " fotogramas procesados antes del límite de 120 s",
            "código " + to_string(codigo) + "; fotogramas procesados = " + to_string(procesados) + "; tiempo = " + num(segundos, 2) + " s",
            ""};
}

Resultado T12(){
    string entrada = archivo("demo_entrada.avi"), exportadoRuta = archivo("demo_estelas.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto [codigo, texto] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas --salida " + comillas(exportadoRuta)));
    if(codigo != 0){
        return {1, "la aplicación exporta el vídeo", "código " + to_string(codigo) + "; " + lineaError(texto), ""};
    }
    VideoCapture original(entrada), exportado(exportadoRuta);
    if(!exportado.isOpened()){
        return {1, "OpenCV abre el vídeo exportado", "no se pudo abrir " + exportadoRuta, ""};
    }

    // Se repite el procesamiento aquí, fotograma a fotograma, y se compara con lo que exportó la aplicación.
    GeneradorEstelas g;
    Mat entradaF, exportadoF, esperado, comparacion;
    int fotogramas = 0, estelasVisibles = 0;
    bool tamOk = true;
    double sumaDif = 0, maxDifFondo = 0;
    Rect parcheFondo(5, 5, 30, 30); // pared lejos de la persona y de los proyectiles
    while(original.read(entradaF) && exportado.read(exportadoF)){
        int t = fotogramas++;
        tamOk = tamOk && exportadoF.size() == TAM_DEMO;
        esperado = g.procesar(entradaF);
        sumaDif += diferenciaMedia(esperado, exportadoF);
        maxDifFondo = std::max(maxDifFondo, diferenciaMedia(exportadoF(parcheFondo), entradaF(parcheFondo)));
        if(t == 100){ // en plena esquiva: cada estela debe notarse fuera del sujeto actual
            Mat sujetoAmpliado;
            dilate(g.mascaraActual, sujetoAmpliado, Mat(), Point(-1, -1), 3);
            Mat fueraDelSujeto = ~sujetoAmpliado;
            for(const Estela &e : g.historial){
                Mat soloEstela = e.mascara & fueraDelSujeto;
                if(countNonZero(soloEstela) > 200 && diferenciaMedia(exportadoF, entradaF, soloEstela) > 15){
                    estelasVisibles++;
                }
            }
            imwrite(archivo("T12_mascara_t100.png"), g.mascaraActual);
        }
        if(t == 100 || t == 140){
            hconcat(entradaF, exportadoF, comparacion);
            imwrite(archivo("T12_comparacion_t" + to_string(t) + ".png"), comparacion);
        }
    }
    int sobrantes = 0;
    while(exportado.read(exportadoF)){
        sobrantes++;
    }
    double difMedia = fotogramas > 0 ? sumaDif / fotogramas : 999;
    bool ok = fotogramas == FOTOGRAMAS_DEMO && sobrantes == 0 && tamOk && difMedia <= 3.0 && maxDifFondo <= 3.0 && estelasVisibles >= 3;
    return {ok ? 0 : 1,
            to_string(FOTOGRAMAS_DEMO) + " fotogramas de 640x360; diferencia media con el procesamiento en memoria <= 3 (pérdida MJPG); "
            "fondo lejano <= 3 niveles; >= 3 estelas visibles en t = 100",
            "fotogramas = " + to_string(fotogramas) + " (+" + to_string(sobrantes) + " sobrantes); tamaño " + (tamOk ? "640x360" : "INCORRECTO") +
                "; diferencia media = " + num(difMedia, 2) + "; fondo lejano máx. = " + num(maxDifFondo, 2) +
                "; estelas visibles en t = 100: " + to_string(estelasVisibles),
            "T12_comparacion_t100.png, T12_comparacion_t140.png, T12_mascara_t100.png, demo_entrada.avi, demo_estelas.avi"};
}

Resultado T13(){
    bool vaciaAlInicio = fs::is_empty(carpeta);
    auto inicio = fs::file_time_type::clock::now() - chrono::seconds(1); // margen: el reloj de archivos es grueso
    string entrada = archivo("demo_entrada.avi"), exportadoRuta = archivo("demo_estelas.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto [codigo, texto] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas --salida " + comillas(exportadoRuta)));
    string lista;
    int archivos = 0;
    bool todosNuevos = true;
    for(const auto &f : fs::directory_iterator(carpeta)){
        archivos++;
        lista += f.path().filename().string() + " (" + to_string(fs::file_size(f.path()) / 1024) + " KiB) ";
        todosNuevos = todosNuevos && fs::last_write_time(f.path()) >= inicio;
    }
    bool ok = vaciaAlInicio && codigo == 0 && archivos == 2 && todosNuevos;
    return {ok ? 0 : 1, "carpeta vacía al inicio; al final solo los 2 vídeos que generó la propia prueba",
            string("vacía al inicio = ") + (vaciaAlInicio ? "sí" : "no") + "; código " + to_string(codigo) + "; archivos: " + lista +
                "; todos creados durante la prueba = " + (todosNuevos ? "sí" : "no"),
            ""};
}

Resultado T14(){
    GeneradorEstelas g;
    calibrarRect(g);
    double sumaFondo = 0, sumaCambio = 0;
    Mat evidencia;
    for(int t = 0; t < 30; t++){
        g.procesar(escenaRect(t, true));
        if(t == 0){
            continue; // el primer fotograma se compara con un fotograma vacío
        }
        sumaFondo += iou(g.mascaraActual, verdadRect(t));
        sumaCambio += iou(g.cambioFotogramas, verdadRect(t));
        if(t == 15){
            hconcat(vector<Mat>{verdadRect(t), g.mascaraActual, g.cambioFotogramas}, evidencia);
        }
    }
    double iouFondo = sumaFondo / 29, iouCambio = sumaCambio / 29;
    imwrite(archivo("T14_verdad_fondo_cambio.png"), evidencia);
    bool ok = iouFondo >= 0.90 && iouCambio < 0.50;
    return {ok ? 0 : 1, "IoU medio: resta con el fondo >= 0.90; absdiff entre fotogramas consecutivos < 0.50 (solo bordes del movimiento)",
            "IoU medio resta con el fondo = " + num(iouFondo) + "; absdiff consecutivo = " + num(iouCambio),
            "T14_verdad_fondo_cambio.png (verdad | resta con el fondo | absdiff consecutivo)"};
}

// Perfil del canal R a lo ancho de [x0, x1): cada valor promedia las filas 100 a 139 para quitar el ruido.
vector<double> perfilR(const Mat &img, int x0, int x1){
    vector<double> perfil;
    for(int x = x0; x < x1; x++){
        perfil.push_back(mean(img(Rect(x, 100, 1, 40)))[2]);
    }
    return perfil;
}

Resultado T15(){
    // Estelas separadas 80 px (separación 10 x 8 px) para medir el contorno sin que se toquen.
    // La estela más reciente es la del fotograma t = 20 (x de 180 a 219); el sujeto actual empieza en x = 252.
    Mat frame;
    auto componerCon = [&frame](int borroso, int difuminado){
        GeneradorEstelas g;
        g.maxEstelas = 3;
        g.separacion = 10;
        g.intensidad = 80;
        g.borroso = borroso;
        g.difuminado = difuminado;
        calibrarRect(g);
        Mat salida;
        for(int t = 0; t < 30; t++){
            frame = escenaRect(t, true);
            salida = g.procesar(frame);
        }
        return salida;
    };
    Mat duro = componerCon(0, 0), difuminada = componerCon(0, 10), borrosa = componerCon(8, 0);

    // 1. Contorno: columnas con un valor intermedio entre la estela (izquierda) y el fondo (derecha).
    auto intermedios = [](const vector<double> &p){
        int n = 0;
        for(double v : p){
            n += v > p.back() + 5 && v < p.front() - 5;
        }
        return n;
    };
    vector<double> pDuro = perfilR(duro, 206, 235), pDifuminado = perfilR(difuminada, 206, 235), pBorroso = perfilR(borrosa, 206, 235);
    int nDuro = intermedios(pDuro), nDifuminado = intermedios(pDifuminado);

    // 2. Sin halo oscuro: el sujeto (R = 220) es más rojo que el fondo (R = 150); si el negro de fuera de la silueta
    //    se mezclara, el contorno bajaría de 150.
    double minimo = std::min(*min_element(pDifuminado.begin(), pDifuminado.end()), *min_element(pBorroso.begin(), pBorroso.end()));

    // 3. Borroso: dentro de la estela el ruido de la silueta se promedia.
    Rect centro(192, 105, 16, 30);
    Scalar media, ruidoNitida, ruidoBorrosa;
    meanStdDev(duro(centro), media, ruidoNitida);
    meanStdDev(borrosa(centro), media, ruidoBorrosa);

    // 4. El fondo lejos de las estelas no cambia.
    Rect lejos(0, 0, 320, 60);
    double maxLejos = std::max(maximaDiferencia(difuminada(lejos), frame(lejos), Mat()), maximaDiferencia(borrosa(lejos), frame(lejos), Mat()));

    Mat zoom, evidencia;
    hconcat(vector<Mat>{duro(Rect(150, 60, 110, 120)), difuminada(Rect(150, 60, 110, 120)), borrosa(Rect(150, 60, 110, 120))}, zoom);
    resize(zoom, evidencia, Size(), 3, 3, INTER_NEAREST);
    imwrite(archivo("T15_duro_difuminado_borroso.png"), evidencia);

    bool ok = nDuro <= 2 && nDifuminado >= 6 && minimo >= COLOR_FONDO[2] - 3 &&
              ruidoBorrosa[2] < 0.8 * ruidoNitida[2] && maxLejos == 0;
    return {ok ? 0 : 1,
            "contorno: <= 2 columnas intermedias con borde duro y >= 6 con difuminado 10; sin halo oscuro (R >= 147); "
            "borroso 8 reduce el ruido dentro de la estela a < 80 %; fondo lejano con diferencia 0",
            "columnas intermedias: duro " + to_string(nDuro) + ", difuminado " + to_string(nDifuminado) +
                "; R mínimo en el contorno = " + num(minimo, 1) + "; ruido dentro (desv. R): nítida " + num(ruidoNitida[2], 2) +
                ", borrosa " + num(ruidoBorrosa[2], 2) + "; fondo lejano máx. = " + num(maxLejos, 0),
            "T15_duro_difuminado_borroso.png (borde duro | difuminado 10 | borroso 8)"};
}

// Persona cuya cara tiene casi el color del fondo (diferencia 25 < umbral 35), como una cara frente a una pared clara.
// conCabello = false: la cara queda arriba del todo y no hay nada encima que la encierre.
Mat escenaCamuflaje(bool conCabello, Mat &verdad, Mat &verdadCara){
    Mat frame(TAM_RECT, CV_8UC3, COLOR_FONDO);
    verdad = Mat::zeros(TAM_RECT, CV_8UC1);
    verdadCara = Mat::zeros(TAM_RECT, CV_8UC1);
    Rect cuerpo(105, 112, 110, 128);
    Point centroCara(160, 85), centroCabello(160, 62);
    Size ejesCara(25, 28), ejesCabello(30, 14);
    rectangle(frame, cuerpo, Scalar(70, 50, 40), FILLED);                                      // suéter
    ellipse(frame, centroCara, ejesCara, 0, 0, 360, COLOR_FONDO + Scalar(25, 25, 25), FILLED); // cara camuflada
    circle(frame, Point(150, 80), 4, Scalar(20, 20, 20), FILLED);                              // ojos
    circle(frame, Point(170, 80), 4, Scalar(20, 20, 20), FILLED);
    line(frame, Point(152, 100), Point(168, 100), Scalar(40, 40, 110), 3);                     // boca
    rectangle(verdad, cuerpo, Scalar(255), FILLED);
    ellipse(verdad, centroCara, ejesCara, 0, 0, 360, Scalar(255), FILLED);
    ellipse(verdadCara, centroCara, ejesCara, 0, 0, 360, Scalar(255), FILLED);
    if(conCabello){ // media elipse superior, oscura
        ellipse(frame, centroCabello, ejesCabello, 0, 180, 360, Scalar(25, 25, 35), FILLED);
        ellipse(verdad, centroCabello, ejesCabello, 0, 180, 360, Scalar(255), FILLED);
        ellipse(verdadCara, centroCabello, ejesCabello, 0, 180, 360, Scalar(0), FILLED);
    }
    agregarRuido(frame, 4.0, conCabello ? 7001 : 7000);
    return frame;
}

Resultado T16(){
    struct Medida { double cara, iouTotal; Mat mascara; };
    auto medir = [](bool conCabello, int canny, bool relleno){
        GeneradorEstelas g;
        g.canny = canny;
        g.rellenoVertical = relleno;
        calibrarRect(g);
        Mat verdad, verdadCara;
        g.procesar(escenaCamuflaje(conCabello, verdad, verdadCara));
        double cara = (double)countNonZero(g.mascaraActual & verdadCara) / countNonZero(verdadCara);
        return Medida{cara, iou(g.mascaraActual, verdad), g.mascaraActual.clone()};
    };
    // Valores por defecto: Canny 30 y relleno apagado.
    Medida aBase = medir(true, 0, false), aCanny = medir(true, 30, false), aRelleno = medir(true, 0, true);
    Medida bRelleno = medir(false, 0, true), bCanny = medir(false, 30, false);

    Mat evidencia;
    hconcat(vector<Mat>{aBase.mascara, aCanny.mascara, bRelleno.mascara, bCanny.mascara}, evidencia);
    imwrite(archivo("T16_cara_camuflada.png"), evidencia);

    bool ok = aBase.cara < 0.5 && aCanny.cara >= 0.95 && aCanny.iouTotal >= 0.90 && aRelleno.cara >= 0.95 &&
              bRelleno.cara < 0.5 && bCanny.cara >= 0.80;
    return {ok ? 0 : 1,
            "con cabello: sin ayudas la cara se pierde (< 50 %); con Canny (por defecto) o con relleno se recupera (>= 95 %); "
            "sin cabello: el relleno solo no basta (< 50 %) y Canny sí (>= 80 %)",
            "cara detectada con cabello: sin ayudas " + num(100 * aBase.cara, 0) + " %, Canny " + num(100 * aCanny.cara, 0) +
                " % (IoU " + num(aCanny.iouTotal) + "), relleno " + num(100 * aRelleno.cara, 0) + " %; sin cabello: relleno " +
                num(100 * bRelleno.cara, 0) + " %, Canny " + num(100 * bCanny.cara, 0) + " %",
            "T16_cara_camuflada.png (con cabello: sin ayudas | Canny; sin cabello: relleno | Canny)"};
}

int main(int argc, char *argv[]){
    if(argc < 2){
        cerr << "Uso: ./pruebas.bin <ruta de vision.bin> [T01..T16]" << endl;
        return 2;
    }
    rutaApp = fs::absolute(argv[1]).string();
    string filtro = argc > 2 ? argv[2] : "";

    vector<tuple<string, string, function<Resultado()>>> pruebas = {
        {"T01", "Procesa una imagen válida sin excepciones", T01},
        {"T02", "La segmentación identifica una región conocida (IoU)", T02},
        {"T03", "No detecta movimiento si la escena no cambia", T03},
        {"T04", "El historial nunca supera el máximo de estelas", T04},
        {"T05", "La transparencia baja con la antigüedad de la estela", T05},
        {"T06", "El fondo estático conserva sus píxeles (no se duplican fotogramas)", T06},
        {"T07", "El sujeto actual queda visible y opaco", T07},
        {"T08", "Parámetros extremos y entradas raras sin accesos inválidos", T08},
        {"T09", "Sin cámara: error controlado", T09},
        {"T10", "Archivo de vídeo inexistente: error controlado", T10},
        {"T11", "El final del vídeo termina el programa sin bloquearse", T11},
        {"T12", "Vídeo exportado: se abre, tamaño, fotogramas y contenido", T12},
        {"T13", "Sin recursos externos ocultos: todo se genera en una carpeta vacía", T13},
        {"T14", "absdiff entre fotogramas consecutivos no da el cuerpo completo", T14},
        {"T15", "Borroso y difuminado: contorno gradual, sin halo oscuro y fondo intacto", T15},
        {"T16", "Cara del color de la pared: Canny y relleno completan la máscara", T16},
    };

    int pasan = 0, fallan = 0, omitidas = 0;
    ostringstream tabla;
    tabla << "| ID | Caso | Esperado | Observado | Evidencia | Resultado |\n|---|---|---|---|---|---|\n";
    for(auto &[id, descripcion, prueba] : pruebas){
        if(!filtro.empty() && filtro != id){
            continue;
        }
        carpeta = fs::path("pruebas_salida") / id;
        fs::remove_all(carpeta);
        fs::create_directories(carpeta);
        Resultado r;
        try{
            r = prueba();
        }catch(const exception &e){
            r = {1, "sin excepciones", string("excepción: ") + e.what(), ""};
        }
        string estado = r.estado == 0 ? "PASA" : (r.estado == 77 ? "OMITIDA" : "FALLA");
        (r.estado == 0 ? pasan : (r.estado == 77 ? omitidas : fallan))++;
        string evidencia = r.evidencia.empty() ? "-" : carpeta.string() + "/: " + r.evidencia;
        cout << "[" << estado << "] " << id << " - " << descripcion << endl
             << "    Esperado:  " << r.esperado << endl
             << "    Observado: " << r.observado << endl
             << "    Evidencia: " << evidencia << endl;
        tabla << "| " << id << " | " << descripcion << " | " << r.esperado << " | " << r.observado << " | "
              << evidencia << " | **" << estado << "** |\n";
    }
    if(pasan + fallan + omitidas == 0){
        cerr << "No existe la prueba " << filtro << endl;
        return 2;
    }
    if(filtro.empty()){
        ofstream("pruebas_salida/reporte.md") << tabla.str();
        cout << "Reporte: pruebas_salida/reporte.md" << endl;
    }
    cout << "Resumen: " << pasan << " pasan, " << fallan << " fallan, " << omitidas << " omitidas" << endl;
    if(fallan > 0){
        return 1;
    }
    return (omitidas > 0 && pasan == 0) ? 77 : 0;
}
