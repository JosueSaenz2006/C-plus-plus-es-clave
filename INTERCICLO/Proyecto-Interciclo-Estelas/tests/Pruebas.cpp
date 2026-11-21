// tests/Pruebas.cpp
// Pruebas automáticas de los dos modos. No necesitan cámara, monitor ni internet:
// todos los fotogramas se generan aquí con cv::Mat.
//   - T01–T16: modo siluetas (GeneradorEstelas, interciclo).
//   - T17–T25: modo eco temporal con boceto (EcoBoceto, Etapa 1 del integrador).
//   - T26–T31: pipeline dual CPU (Mat) / OpenCL (UMat) (Etapa 2). Sin OpenCL, T26 y T31 quedan omitidas.
//   - Escena simple: fondo uniforme + rectángulo que avanza en horizontal (con ruido de sensor).
//   - Escena de demostración: fondo con textura + persona esquemática que esquiva proyectiles virtuales.
//
// Uso:  ./pruebas.bin <ruta de vision.bin> [T01..T31]
//       Sin identificador ejecuta todas y escribe pruebas_salida/reporte.md
// Código de salida: 0 = PASA, 1 = FALLA, 77 = OMITIDA (CTest la muestra como "Skipped").

#include "Utilidades.hpp"
#include "EcoBoceto.hpp"
#include "Rendimiento.hpp"

#include <algorithm>
#include <numeric>    // accumulate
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

#include <opencv2/core/ocl.hpp>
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
    // El modo por defecto ahora es eco: esta prueba compara con GeneradorEstelas, así que pide el modo siluetas.
    auto [codigo, texto] = ejecutar(comandoApp(comillas(entrada) + " --modo siluetas --sin-ventanas --salida " + comillas(exportadoRuta)));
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

// ======================= Etapa 1 del integrador: eco temporal con boceto (EcoBoceto) =======================

string cientifico(double valor){
    ostringstream texto;
    texto << scientific << setprecision(1) << valor;
    return texto.str();
}

// Pesos según la definición, calculados aquí sin usar EcoBoceto::pesos: alfa para la capa actual, el resto por igual.
vector<double> pesosDefinicion(int n, double alfa, int disponibles){
    vector<double> w(disponibles, n == 1 ? 1.0 : (1.0 - alfa) / (n - 1));
    w[0] = n == 1 ? 1.0 : alfa;
    double suma = accumulate(w.begin(), w.end(), 0.0);
    for(double &v : w){
        v /= suma;
    }
    return w;
}

// Eco según la definición, en doble precisión: O = sum_k w_k * capas[t - k*Delta] (la capa t es la última de la cola).
Mat ecoDefinicion(const deque<Mat> &capas, const vector<double> &w, int delta){
    Mat acumulado = Mat::zeros(capas.back().size(), CV_64FC3), capa, salida;
    for(size_t k = 0; k < w.size(); k++){
        capas[capas.size() - 1 - k * delta].convertTo(capa, CV_64FC3);
        acumulado += w[k] * capa;
    }
    acumulado.convertTo(salida, CV_8UC3);
    return salida;
}

Resultado T17(){
    struct Caso { int capas, alfa, disponibles; vector<double> esperado; };
    vector<Caso> casos = {
        {5, 20, 5, {0.2, 0.2, 0.2, 0.2, 0.2}},                         // referencia: cinco capas iguales
        {5, 60, 5, {0.6, 0.1, 0.1, 0.1, 0.1}},                         // sujeto actual más marcado
        {5, 100, 5, {1, 0, 0, 0, 0}},                                  // solo el fotograma actual
        {5, 0, 5, {0, 0.25, 0.25, 0.25, 0.25}},                        // solo el pasado
        {9, 20, 9, {0.2, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1, 0.1}},
        {1, 30, 1, {1}},                                               // una capa: el vídeo original
        {5, 20, 2, {0.5, 0.5}},                                        // inicio del vídeo: faltan capas, se renormaliza
        {5, 60, 3, {0.75, 0.125, 0.125}},
        {5, 0, 1, {1}},                                                // alfa = 0 sin ecos todavía: queda el actual
    };
    EcoBoceto e;
    double errorMax = 0;
    int tamanosMal = 0;
    for(const Caso &c : casos){
        e.capas = c.capas;
        e.pesoActual = c.alfa;
        vector<double> w = e.pesos(c.disponibles);
        if(w.size() != c.esperado.size()){
            tamanosMal++;
            continue;
        }
        for(size_t i = 0; i < w.size(); i++){
            errorMax = std::max(errorMax, fabs(w[i] - c.esperado[i]));
        }
    }
    double sumaMax = 0; // |suma - 1| en todas las combinaciones
    for(int n = 1; n <= 9; n++){
        for(int alfa = 0; alfa <= 100; alfa += 10){
            for(int d = 1; d <= n; d++){
                e.capas = n;
                e.pesoActual = alfa;
                vector<double> w = e.pesos(d);
                sumaMax = std::max(sumaMax, fabs(accumulate(w.begin(), w.end(), 0.0) - 1.0));
            }
        }
    }
    e.capas = 2;
    e.separacion = 9;
    e.pesoActual = 90;
    e.boceto = true;
    e.efectoActivo = false;
    e.presetReferencia();
    bool presetOk = e.capas == 5 && e.separacion == 2 && e.pesoActual == 20 && !e.boceto && e.efectoActivo;
    bool ok = tamanosMal == 0 && errorMax < 1e-12 && sumaMax < 1e-12 && presetOk;
    return {ok ? 0 : 1,
            "9 casos con pesos conocidos (error < 1e-12); |suma - 1| < 1e-12 para N = 1..9, alfa = 0..100 % y 1..N capas "
            "disponibles; el preset deja N = 5, Delta = 2, alfa = 20 % y sin boceto",
            "error máximo = " + cientifico(errorMax) + "; |suma - 1| máxima = " + cientifico(sumaMax) + "; tamaños incorrectos = " +
                to_string(tamanosMal) + "; preset " + (presetOk ? "correcto" : "INCORRECTO"),
            ""};
}

// Fotograma uniforme con un nivel distinto en cada instante: si se eligiera mal una capa, la suma cambiaría.
int nivelFotograma(int t){ return 20 + (t * 37) % 200; }

Resultado T18(){
    struct Config { int capas, separacion, alfa; };
    vector<Config> configs = {{5, 2, 20}, {5, 2, 60}, {3, 4, 30}, {9, 1, 10}, {4, 10, 50}, {9, 10, 20}, {1, 3, 20}};
    double errorMax = 0;
    int bufferMal = 0;
    size_t bufferMax = 0;
    for(const Config &c : configs){
        EcoBoceto e;
        e.boceto = false;
        e.capas = c.capas;
        e.separacion = c.separacion;
        e.pesoActual = c.alfa;
        int capacidad = (c.capas - 1) * c.separacion + 1;
        for(int t = 0; t < 100; t++){
            Mat salida = e.procesar(Mat(4, 4, CV_8UC3, Scalar::all(nivelFotograma(t))));
            int disponibles = std::min(c.capas, t / c.separacion + 1);
            vector<double> w = pesosDefinicion(c.capas, c.alfa / 100.0, disponibles);
            double esperado = 0;
            for(int k = 0; k < disponibles; k++){
                esperado += w[k] * nivelFotograma(t - k * c.separacion);
            }
            errorMax = std::max(errorMax, fabs(salida.at<Vec3b>(0, 0)[0] - esperado));
            bufferMax = std::max(bufferMax, e.buffer.size());
            bufferMal += (int)e.buffer.size() != std::min(t + 1, capacidad);
        }
    }
    bool ok = errorMax <= 0.501 && bufferMal == 0 && bufferMax <= 81;
    return {ok ? 0 : 1,
            "7 configuraciones x 100 fotogramas: salida = sum_k w_k * v(t - k*Delta) con error <= 0,5 niveles (un solo redondeo); "
            "el búfer guarda exactamente min(t + 1, (N - 1)*Delta + 1) fotogramas",
            "error máximo = " + num(errorMax, 3) + " niveles; instantes con búfer incorrecto = " + to_string(bufferMal) +
                "; búfer máximo = " + to_string(bufferMax) + " fotogramas (N = 9, Delta = 10)",
            ""};
}

Resultado T19(){
    const Mat fondo = fondoDemo(); // pared con degradado, juntas, cuadro, lámpara y texto
    auto escena = [&fondo](int t, bool ruido){
        Mat f = fondo.clone();
        rectangle(f, Rect(20 + 10 * t, 150, 60, 150), Scalar(40, 160, 40), FILLED); // sujeto que cruza la escena
        if(ruido){
            agregarRuido(f, 4.0, 9000 + t);
        }
        return f;
    };
    Rect banda(0, 0, 640, 100); // franja que el sujeto no alcanza, ni a través de los filtros ni de las celdas de CLAHE

    // a) Sin ruido: en la franja, la salida es idéntica a la entrada (color) o al boceto del fotograma solo (boceto).
    EcoBoceto color, boceto, solo;
    color.boceto = false;
    double difColor = 0, difBoceto = 0;
    for(int t = 0; t < 40; t++){
        Mat f = escena(t, false);
        difColor = std::max(difColor, maximaDiferencia(color.procesar(f)(banda), f(banda), Mat()));
        Mat s = solo.bocetar(f).clone();
        difBoceto = std::max(difBoceto, maximaDiferencia(boceto.procesar(f)(banda), s(banda), Mat()));
    }

    // b) Con ruido de sensor (sigma = 4): 5 capas iguales reducen el ruido a sqrt(sum w_k^2) = sqrt(0,2) = 0,45
    //    y el parpadeo del trazo, comparado con una sola capa (N = 1).
    EcoBoceto colorRuido, boceto5, boceto1;
    colorRuido.boceto = false;
    boceto1.capas = 1;
    Mat limpio = fondo(banda), anterior5, anterior1;
    double errorEntrada = 0, errorSalida = 0, parpadeo5 = 0, parpadeo1 = 0;
    for(int t = 0; t < 40; t++){
        Mat f = escena(t, true);
        Mat o = colorRuido.procesar(f), b5 = boceto5.procesar(f), b1 = boceto1.procesar(f);
        if(t >= 9){ // búfer lleno
            errorEntrada += diferenciaMedia(f(banda), limpio);
            errorSalida += diferenciaMedia(o(banda), limpio);
            parpadeo5 += diferenciaMedia(b5(banda), anterior5(banda));
            parpadeo1 += diferenciaMedia(b1(banda), anterior1(banda));
        }
        anterior5 = b5;
        anterior1 = b1;
    }
    double razonRuido = errorSalida / errorEntrada, razonParpadeo = parpadeo1 > 0 ? parpadeo5 / parpadeo1 : 0;
    bool ok = difColor == 0 && difBoceto == 0 && razonRuido <= 0.55 && razonParpadeo <= 0.7;
    return {ok ? 0 : 1,
            "sin ruido: diferencia 0 en el fondo, en color y en boceto; con ruido sigma = 4: error del fondo <= 0,55 del de "
            "la entrada (teoría 0,45) y parpadeo del boceto <= 0,7 del de una sola capa",
            "diferencia máxima sin ruido: color " + num(difColor, 0) + ", boceto " + num(difBoceto, 0) +
                "; error medio del fondo: entrada " + num(errorEntrada / 31, 2) + ", salida " + num(errorSalida / 31, 2) +
                " niveles (razón " + num(razonRuido, 2) + "); parpadeo del boceto: N = 1 " + num(parpadeo1 / 31, 2) +
                ", N = 5 " + num(parpadeo5 / 31, 2) + " (razón " + num(razonParpadeo, 2) + ")",
            ""};
}

Resultado T20(){
    // Escena sin ruido: fondo B uniforme y rectángulo S de 40 px que avanza 8 px por fotograma (los de T01–T16).
    auto escena = [](int t){
        Mat f(TAM_RECT, CV_8UC3, COLOR_FONDO);
        rectangle(f, rectSujeto(t), COLOR_SUJETO, FILLED);
        return f;
    };
    struct Config { int separacion, alfa; };
    const int t = 30;
    double difMax = 0;
    bool opacidadesOk = true;
    string opacidades;
    for(Config c : {Config{2, 20}, Config{6, 60}}){
        EcoBoceto e;
        e.boceto = false;
        e.separacion = c.separacion;
        e.pesoActual = c.alfa;
        Mat salida;
        for(int i = 0; i <= t; i++){
            salida = e.procesar(escena(i));
        }
        // Cada píxel recibe la suma de los pesos de las copias que lo cubren: O = B + cobertura * (S - B).
        vector<double> w = pesosDefinicion(5, c.alfa / 100.0, 5);
        Mat cobertura = Mat::zeros(TAM_RECT, CV_64F), esperado(TAM_RECT, CV_8UC3);
        for(int k = 0; k < 5; k++){
            Mat zona = cobertura(rectSujeto(t - k * c.separacion) & Rect(Point(0, 0), TAM_RECT));
            zona += w[k];
        }
        for(int y = 0; y < esperado.rows; y++){
            for(int x = 0; x < esperado.cols; x++){
                double cob = cobertura.at<double>(y, x);
                for(int canal = 0; canal < 3; canal++){
                    esperado.at<Vec3b>(y, x)[canal] =
                        saturate_cast<uchar>(COLOR_FONDO[canal] + cob * (COLOR_SUJETO[canal] - COLOR_FONDO[canal]));
                }
            }
        }
        difMax = std::max(difMax, maximaDiferencia(salida, esperado, Mat()));
        if(c.separacion == 6){ // copias separadas (48 px > 40 px de ancho): se mide la opacidad de cada una
            for(int k = 0; k < 5; k++){
                Rect r = rectSujeto(t - k * c.separacion);
                Rect centro(r.x + 10, r.y + 20, 20, 40);
                double medida = (mean(salida(centro))[1] - COLOR_FONDO[1]) / (COLOR_SUJETO[1] - COLOR_FONDO[1]);
                opacidadesOk = opacidadesOk && fabs(medida - w[k]) <= 0.02;
                opacidades += (k ? ", " : "") + num(medida, 3);
            }
            Mat evidencia;
            resize(salida, evidencia, Size(), 2, 2, INTER_NEAREST);
            imwrite(archivo("T20_copias_alfa60.png"), evidencia);
        }
    }
    bool ok = difMax <= 1 && opacidadesOk;
    return {ok ? 0 : 1,
            "diferencia <= 1 nivel con la composición calculada (O = B + suma de los w_k de las copias que cubren cada píxel), "
            "con copias solapadas (Delta = 2, alfa = 20 %) y separadas (Delta = 6, alfa = 60 %); opacidad medida = w_k +- 0,02",
            "diferencia máxima = " + num(difMax, 0) + " niveles; opacidades medidas con alfa = 60 % (k = 0..4): " + opacidades +
                " (esperadas 0,600, 0,100, 0,100, 0,100, 0,100)",
            "T20_copias_alfa60.png"};
}

Resultado T21(){
    double sumaMax = 0, asimetriaMax = 0, planoMax = 0;
    int formaMal = 0;
    for(int k : {3, 5, 7, 9, 11, 15, 21, 31}){
        Mat h = EcoBoceto::kernelDoG(k), traspuesta, volteada, respuestaPlano;
        int r = k / 2;
        // Forma de "sombrero mexicano": centro positivo y periferia negativa
        formaMal += !(h.rows == k && h.cols == k && h.type() == CV_32F && h.at<float>(r, r) > 0 && h.at<float>(0, 0) < 0);
        sumaMax = std::max(sumaMax, fabs(sum(h)[0]));
        transpose(h, traspuesta);
        flip(h, volteada, -1);
        asimetriaMax = std::max({asimetriaMax, norm(h, traspuesta, NORM_INF), norm(h, volteada, NORM_INF)});
        filter2D(Mat(64, 64, CV_8U, Scalar(128)), respuestaPlano, CV_32F, h);
        planoMax = std::max(planoMax, norm(respuestaPlano, NORM_INF));
    }

    // Borde vertical entre x = 31 y x = 32: negativo en el lado oscuro, positivo en el claro, nulo lejos,
    // antisimétrico y proporcional al contraste (el filtro es lineal).
    auto bordeVertical = [](int izquierda, int derecha){
        Mat b(64, 64, CV_8U, Scalar(izquierda));
        b(Rect(32, 0, 32, 64)).setTo(derecha);
        return b;
    };
    Mat h11 = EcoBoceto::kernelDoG(11), e120, e60;
    filter2D(bordeVertical(60, 180), e120, CV_32F, h11);
    filter2D(bordeVertical(90, 150), e60, CV_32F, h11);
    float oscuro = e120.at<float>(32, 31), claro = e120.at<float>(32, 32), lejos = e120.at<float>(32, 8);
    bool bordeOk = oscuro < 0 && claro > 0 && fabs(lejos) < 1e-3 && fabs(oscuro + claro) < 1e-3 &&
                   fabs(e60.at<float>(32, 31) - oscuro / 2) < 1e-3;

    // El trazo cae solo en el lado oscuro del borde (sin filtros previos ni dilatación).
    EcoBoceto e;
    e.clahe = 0;
    e.mediana = 1;
    e.bilateral = 0;
    e.morfologia = 1;
    Mat bordeColor;
    cvtColor(bordeVertical(60, 180), bordeColor, COLOR_GRAY2BGR);
    e.bocetar(bordeColor);
    int trazoOscuro = countNonZero(e.trazos(Rect(0, 0, 32, 64))), trazoClaro = countNonZero(e.trazos(Rect(32, 0, 32, 64)));

    double hMin, hMax;
    minMaxLoc(h11, &hMin, &hMax);
    Mat vista;
    normalize(h11, vista, 0, 255, NORM_MINMAX, CV_8U);
    resize(vista, vista, Size(), 24, 24, INTER_NEAREST);
    imwrite(archivo("T21_kernel_dog_k11.png"), vista);

    bool ok = formaMal == 0 && sumaMax < 1e-6 && asimetriaMax < 1e-6 && planoMax < 1e-3 && bordeOk && trazoOscuro > 0 && trazoClaro == 0;
    return {ok ? 0 : 1,
            "k = 3..31: k x k, centro > 0 y esquina < 0, |suma| < 1e-6, simétrico, respuesta < 1e-3 en una zona plana; en un borde "
            "60|180: E < 0 en el lado oscuro, E > 0 en el claro, ~0 lejos, antisimétrico y E/2 con la mitad de contraste; "
            "trazo solo en el lado oscuro",
            "formas incorrectas = " + to_string(formaMal) + "; |suma| máx. = " + cientifico(sumaMax) + "; asimetría máx. = " +
                cientifico(asimetriaMax) + "; respuesta en zona plana máx. = " + cientifico(planoMax) + "; borde k = 11: E = " +
                num(oscuro, 2) + " (oscuro), " + num(claro, 2) + " (claro), " + cientifico(lejos) + " (lejos), con contraste 60: " +
                num(e60.at<float>(32, 31), 2) + "; píxeles de trazo: lado oscuro " + to_string(trazoOscuro) + ", lado claro " +
                to_string(trazoClaro) + "; kernel k = 11: centro " + num(hMax, 4) + ", mínimo " + num(hMin, 4),
            "T21_kernel_dog_k11.png"};
}

Resultado T22(){
    auto apagarTodos = [](EcoBoceto &e){
        e.clahe = 0;
        e.mediana = 1;
        e.bilateral = 0;
        e.morfologia = 1;
    };
    auto bocetarGris = [](EcoBoceto &e, const Mat &gris){
        Mat color;
        cvtColor(gris, color, COLOR_GRAY2BGR);
        e.bocetar(color);
    };
    vector<Mat> filas; // evidencia: entrada | trazo sin el filtro | trazo con el filtro
    auto guardarFila = [&filas](const Mat &entrada, const Mat &trazoSin, const Mat &trazoCon){
        Mat a, b, fila;
        bitwise_not(trazoSin, a);
        bitwise_not(trazoCon, b);
        hconcat(vector<Mat>{entrada, a, b}, fila);
        filas.push_back(fila);
    };
    EcoBoceto e;
    Mat trazoSin;

    // 1) CLAHE: penumbra con el modelo I = L * R. La reflectancia R es papel 200 con cuadrados de 120 y la iluminación
    //    L baja de 1,0 (izquierda) a 0,2 (derecha): los mismos bordes tienen mucho menos contraste en la zona oscura.
    Mat penumbra(128, 128, CV_8U), contorno = Mat::zeros(128, 128, CV_8U), banda;
    for(int y = 0; y < 128; y++){
        for(int x = 0; x < 128; x++){
            bool cuadro = (x / 16) % 2 == 1 && (y / 16) % 2 == 1;
            penumbra.at<uchar>(y, x) = saturate_cast<uchar>((1.0 - 0.8 * x / 127.0) * (cuadro ? 120 : 200));
        }
    }
    for(int y = 16; y < 128; y += 32){
        for(int x = 16; x < 128; x += 32){
            rectangle(contorno, Rect(x, y, 16, 16), Scalar(255), 1);
        }
    }
    dilate(contorno, banda, Mat(), Point(-1, -1), 3);
    Mat bandaClara = banda.clone(), bandaOscura = banda.clone();
    bandaClara(Rect(48, 0, 80, 128)).setTo(0);  // zona clara: x < 48
    bandaOscura(Rect(0, 0, 80, 128)).setTo(0);  // zona oscura: x >= 80
    apagarTodos(e);
    bocetarGris(e, penumbra);
    bool identidadClahe = maximaDiferencia(e.ecualizada, e.gris, Mat()) == 0;
    double oscuraSin = mean(e.trazos, bandaOscura)[0], razonSin = oscuraSin / mean(e.trazos, bandaClara)[0];
    trazoSin = e.trazos.clone();
    e.clahe = 20;
    bocetarGris(e, penumbra);
    double oscuraCon = mean(e.trazos, bandaOscura)[0], razonCon = oscuraCon / mean(e.trazos, bandaClara)[0];
    guardarFila(penumbra, trazoSin, e.trazos);

    // 2) Mediana: gris uniforme con un 2 % de ruido impulsivo (sal y pimienta).
    Mat impulsos(128, 128, CV_8U, Scalar(128));
    RNG rng(321);
    for(int i = 0; i < 128 * 128 * 2 / 100; i++){
        impulsos.at<uchar>(rng.uniform(0, 128), rng.uniform(0, 128)) = rng.uniform(0, 2) ? 255 : 0;
    }
    apagarTodos(e);
    bocetarGris(e, impulsos);
    bool identidadMediana = maximaDiferencia(e.sinImpulsos, e.ecualizada, Mat()) == 0;
    int medianaSin = countNonZero(e.trazos);
    trazoSin = e.trazos.clone();
    e.mediana = 5;
    bocetarGris(e, impulsos);
    int medianaCon = countNonZero(e.trazos);
    guardarFila(impulsos, trazoSin, e.trazos);

    // 3) Bilateral: borde fuerte (60 | 180) con una textura suave encima (+-10 niveles, periodo 8 px).
    Mat rayas(128, 128, CV_8U), zonaTextura = Mat::zeros(128, 128, CV_8U), zonaBorde = Mat::zeros(128, 128, CV_8U);
    for(int y = 0; y < 128; y++){
        for(int x = 0; x < 128; x++){
            rayas.at<uchar>(y, x) = saturate_cast<uchar>((x < 64 ? 60 : 180) + 10 * sin(2 * CV_PI * y / 8));
        }
    }
    zonaTextura(Rect(8, 8, 40, 112)).setTo(255);
    zonaTextura(Rect(80, 8, 40, 112)).setTo(255);
    zonaBorde(Rect(61, 8, 6, 112)).setTo(255);
    apagarTodos(e);
    bocetarGris(e, rayas);
    bool identidadBilateral = maximaDiferencia(e.suavizada, e.sinImpulsos, Mat()) == 0;
    int texturaSin = countNonZero(e.trazos & zonaTextura);
    double bordeSin = mean(e.trazos, zonaBorde)[0];
    trazoSin = e.trazos.clone();
    e.bilateral = 9;
    bocetarGris(e, rayas);
    int texturaCon = countNonZero(e.trazos & zonaTextura);
    double bordeCon = mean(e.trazos, zonaBorde)[0];
    guardarFila(rayas, trazoSin, e.trazos);

    // 4) Morfología: una línea de 1 px. Sin morfología, el trazo es exactamente la rampa
    //    D = min(255, 50 * max(0, -E - tau)); con la dilatación, el área crece con el tamaño del elemento.
    Mat linea(128, 128, CV_8U, Scalar(255));
    line(linea, Point(64, 16), Point(64, 112), Scalar(0), 1);
    apagarTodos(e);
    bocetarGris(e, linea);
    Mat rampa(e.respuesta.size(), CV_8U);
    for(int y = 0; y < rampa.rows; y++){
        for(int x = 0; x < rampa.cols; x++){
            double r = -e.respuesta.at<float>(y, x) - e.umbralTrazo;
            rampa.at<uchar>(y, x) = saturate_cast<uchar>(50.0 * std::max(0.0, r));
        }
    }
    bool rampaOk = maximaDiferencia(e.trazos, rampa, Mat()) <= 1;
    trazoSin = e.trazos.clone();
    vector<int> areas;
    for(int m : {1, 3, 5, 7}){
        e.morfologia = m;
        bocetarGris(e, linea);
        areas.push_back(countNonZero(e.trazos));
    }
    guardarFila(linea, trazoSin, e.trazos);
    bool morfologiaOk = areas[0] < areas[1] && areas[1] < areas[2] && areas[2] < areas[3];

    Mat evidencia;
    vconcat(filas, evidencia);
    resize(evidencia, evidencia, Size(), 2, 2, INTER_NEAREST);
    imwrite(archivo("T22_filtros_sin_con.png"), evidencia);

    bool identidades = identidadClahe && identidadMediana && identidadBilateral && rampaOk;
    bool ok = identidades && oscuraSin > 0 && oscuraCon >= 1.3 * oscuraSin && razonCon >= razonSin + 0.15 && medianaSin > 0 &&
              medianaCon <= 0.1 * medianaSin && texturaSin > 0 && texturaCon <= 0.3 * texturaSin && bordeSin > 0 &&
              bordeCon >= 0.7 * bordeSin && morfologiaOk;
    return {ok ? 0 : 1,
            "apagado, cada filtro copia su entrada (y sin morfología el trazo es la rampa exacta); encendido: con CLAHE el trazo "
            "de la zona en penumbra sube >= 1,3 veces y el cociente oscura/clara sube >= 0,15 (menos dependencia de la luz); "
            "la mediana quita >= 90 % del trazo de los impulsos; el bilateral quita >= 70 % del trazo de la textura y conserva "
            ">= 70 % del borde fuerte; el área del trazo crece con la dilatación",
            "identidades " + string(identidades ? "correctas" : "INCORRECTAS") + "; CLAHE: oscuridad del contorno en penumbra " +
                num(oscuraSin, 1) + " -> " + num(oscuraCon, 1) + ", cociente oscura/clara " + num(razonSin, 2) + " -> " +
                num(razonCon, 2) + "; mediana: píxeles de trazo " + to_string(medianaSin) + " -> " +
                to_string(medianaCon) + "; bilateral: trazo en la textura " + to_string(texturaSin) + " -> " +
                to_string(texturaCon) + " px, oscuridad media en el borde fuerte " + num(bordeSin, 1) + " -> " + num(bordeCon, 1) +
                "; morfología: área del trazo con 1/3/5/7 = " + to_string(areas[0]) + "/" + to_string(areas[1]) + "/" +
                to_string(areas[2]) + "/" + to_string(areas[3]) + " px",
            "T22_filtros_sin_con.png (filas: CLAHE, mediana, bilateral, morfología; columnas: entrada | sin | con)"};
}

Resultado T23(){
    const int delta = 2;
    const vector<double> w(5, 0.2);
    EcoBoceto e, porFotograma, invertido, referencia;
    referencia.presetReferencia(); // estela en color de referencia, solo para la figura
    deque<Mat> originales, bocetos;
    double difBoceto = 0;
    Mat entrada100, salida100, invertida100, referencia100;
    for(int t = 0; t <= 100; t++){
        Mat f = escenaDemo(t);
        originales.push_back(f);
        bocetos.push_back(porFotograma.bocetar(f).clone());
        if(originales.size() > 9){
            originales.pop_front();
            bocetos.pop_front();
        }
        Mat salida = e.procesar(f), color = referencia.procesar(f);
        if(t >= 8){
            difBoceto = std::max(difBoceto, maximaDiferencia(salida, ecoDefinicion(bocetos, w, delta), Mat()));
        }
        if(t == 100){
            entrada100 = f;
            salida100 = salida;
            referencia100 = color;
            invertida100 = invertido.bocetar(ecoDefinicion(originales, w, delta)).clone(); // orden contrario: boceto del promedio
        }
    }
    // Oscuridad del trazo donde estuvo la persona en t - 2, ..., t - 8, lejos de la persona actual.
    Mat actual, mascara, actualAmpliada, zona = Mat::zeros(TAM_DEMO, CV_8U);
    escenaDemo(100, &actual);
    for(int k = 1; k < 5; k++){
        escenaDemo(100 - k * delta, &mascara);
        zona |= mascara;
    }
    dilate(actual, actualAmpliada, Mat(), Point(-1, -1), 8);
    zona &= ~actualAmpliada;
    auto oscuridad = [&zona](const Mat &imagen){
        Mat gris;
        cvtColor(imagen, gris, COLOR_BGR2GRAY);
        return 255.0 - mean(gris, zona)[0];
    };
    double trazoEcos = oscuridad(salida100), trazoInvertido = oscuridad(invertida100);

    // Boceto desactivado: el búfer se reinicia y la salida es la estela de los fotogramas originales.
    e.boceto = false;
    int bufferTrasCambio = -1;
    double difColor = 0;
    for(int t = 101; t <= 110; t++){
        Mat f = escenaDemo(t);
        originales.push_back(f);
        if(originales.size() > 9){
            originales.pop_front();
        }
        Mat salida = e.procesar(f);
        if(t == 101){
            bufferTrasCambio = (int)e.buffer.size();
        }
        if(t >= 109){
            difColor = std::max(difColor, maximaDiferencia(salida, ecoDefinicion(originales, w, delta), Mat()));
        }
    }
    // Efecto desactivado: el vídeo original sin cambios.
    e.efectoActivo = false;
    Mat f = escenaDemo(111);
    double difApagado = maximaDiferencia(e.procesar(f), f, Mat());
    bool bufferVacio = e.buffer.empty();

    Mat figura;
    hconcat(vector<Mat>{entrada100, referencia100, salida100}, figura);
    imwrite(archivo("T23_original_referencia_boceto_t100.png"), figura);

    bool ok = difBoceto <= 1 && difColor <= 1 && bufferTrasCambio == 1 && difApagado == 0 && bufferVacio &&
              trazoEcos >= 1.3 * trazoInvertido;
    return {ok ? 0 : 1,
            "salida = sum_k w_k * Boceto(I(t - k*Delta)) (diferencia <= 1); los ecos conservan su trazo: oscuridad en la zona de "
            "los ecos >= 1,3 veces la del orden contrario (boceto del promedio); al apagar el boceto el búfer se reinicia y "
            "la salida es la estela de los originales (<= 1); con el efecto apagado, salida = entrada",
            "diferencia con la definición: boceto " + num(difBoceto, 0) + ", color " + num(difColor, 0) +
                "; oscuridad en la zona de los ecos: boceto y luego eco " + num(trazoEcos, 1) + ", eco y luego boceto " +
                num(trazoInvertido, 1) + "; búfer tras apagar el boceto = " + to_string(bufferTrasCambio) +
                " fotograma; efecto apagado: diferencia " + num(difApagado, 0) + ", búfer " + (bufferVacio ? "vacío" : "NO vacío"),
            "T23_original_referencia_boceto_t100.png (original | preset de referencia en color | eco con boceto)"};
}

Resultado T24(){
    struct Caso { int capas, separacion, peso, clahe, mediana, bilateral, morfologia, kernel, trazo, color; bool boceto, efecto; };
    vector<Caso> casos = {
        {-5, -5, -5, -5, -5, -5, -5, -5, -5, -5, true, true},
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, true, true},
        {999, 999, 999, 999, 999, 999, 999, 999, 999, 999, true, true},
        {9, 10, 100, 40, 15, 25, 15, 31, 50, 100, true, true},    // máximos de los trackbars
        {1, 1, 0, 0, 1, 0, 1, 3, 0, 0, true, true},               // mínimos útiles
        {9, 10, 0, 0, 2, 2, 2, 2, 0, 50, true, true},             // tamaños pares: se corrigen a impares
        {5, 2, 20, 20, 5, 9, 3, 11, 1, 0, false, true},           // referencia en color
        {5, 2, 20, 20, 5, 9, 3, 11, 1, 0, true, false},           // efecto apagado
    };
    int fallos = 0;
    for(const Caso &c : casos){
        EcoBoceto e;
        e.capas = c.capas;
        e.separacion = c.separacion;
        e.pesoActual = c.peso;
        e.clahe = c.clahe;
        e.mediana = c.mediana;
        e.bilateral = c.bilateral;
        e.morfologia = c.morfologia;
        e.kernelPropio = c.kernel;
        e.umbralTrazo = c.trazo;
        e.color = c.color;
        e.boceto = c.boceto;
        e.efectoActivo = c.efecto;
        for(int t = 0; t < 12; t++){
            Mat salida = e.procesar(escenaRect(t, true));
            fallos += !(salida.size() == TAM_RECT && salida.type() == CV_8UC3 &&
                        (int)e.buffer.size() <= e.capacidadBuffer() && e.capacidadBuffer() <= 81);
        }
    }
    // Entradas no válidas o raras, con la carga máxima de los filtros.
    EcoBoceto e;
    e.kernelPropio = 31;
    e.bilateral = 25;
    e.mediana = 15;
    e.morfologia = 15;
    int rarasOk = 0;
    rarasOk += e.procesar(Mat()).empty();
    rarasOk += e.procesar(Mat(TAM_RECT, CV_8UC1, Scalar(9))).empty();
    rarasOk += e.procesar(Mat(TAM_RECT, CV_32FC3, Scalar::all(0.5))).empty();
    for(Size tam : {Size(1, 1), Size(2, 3), Size(160, 120), TAM_RECT}){ // cada cambio de tamaño reinicia el búfer
        Mat salida, reducido;
        for(int t = 0; t < 12; t++){
            resize(escenaRect(t, true), reducido, tam, 0, 0, INTER_NEAREST);
            salida = e.procesar(reducido);
        }
        rarasOk += salida.size() == tam && (int)e.buffer.size() <= e.capacidadBuffer();
    }
    bool ok = fallos == 0 && rarasOk == 7;
    return {ok ? 0 : 1,
            to_string(casos.size()) + " combinaciones extremas x 12 fotogramas y 7 entradas raras (vacía, gris, flotante, 1x1, 2x3, "
            "cambios de tamaño) con la carga máxima de filtros, sin excepciones, tamaños incorrectos ni búfer desbordado",
            "comprobaciones fallidas = " + to_string(fallos) + "; entradas raras correctas = " + to_string(rarasOk) + "/7",
            ""};
}

Resultado T25(){
    string entrada = archivo("demo_entrada.avi"), exportadoRuta = archivo("demo_eco.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto [codigo, texto] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas --salida " + comillas(exportadoRuta))); // modo por defecto
    if(codigo != 0){
        return {1, "la aplicación exporta el vídeo en modo eco", "código " + to_string(codigo) + "; " + lineaError(texto), ""};
    }
    bool anunciaEco = texto.find("Modo eco") != string::npos;
    VideoCapture original(entrada), exportado(exportadoRuta);
    if(!exportado.isOpened()){
        return {1, "OpenCV abre el vídeo exportado", "no se pudo abrir " + exportadoRuta, ""};
    }
    EcoBoceto g; // mismos valores por defecto que la aplicación
    Mat entradaF, exportadoF, comparacion;
    int fotogramas = 0;
    bool tamOk = true;
    double sumaDif = 0;
    while(original.read(entradaF) && exportado.read(exportadoF)){
        int t = fotogramas++;
        tamOk = tamOk && exportadoF.size() == TAM_DEMO;
        sumaDif += diferenciaMedia(g.procesar(entradaF), exportadoF);
        if(t == 100){
            hconcat(entradaF, exportadoF, comparacion);
            imwrite(archivo("T25_comparacion_t100.png"), comparacion);
        }
    }
    int sobrantes = 0;
    while(exportado.read(exportadoF)){
        sobrantes++;
    }
    double difMedia = fotogramas > 0 ? sumaDif / fotogramas : 999;
    bool ok = anunciaEco && fotogramas == FOTOGRAMAS_DEMO && sobrantes == 0 && tamOk && difMedia <= 3.0;
    return {ok ? 0 : 1,
            "sin --modo la aplicación usa el eco; " + to_string(FOTOGRAMAS_DEMO) + " fotogramas de 640x360; diferencia media con "
            "EcoBoceto en memoria <= 3 niveles (pérdida MJPG)",
            string("modo eco ") + (anunciaEco ? "anunciado" : "NO anunciado") + "; fotogramas = " + to_string(fotogramas) + " (+" +
                to_string(sobrantes) + " sobrantes); tamaño " + (tamOk ? "640x360" : "INCORRECTO") + "; diferencia media = " +
                num(difMedia, 2),
            "T25_comparacion_t100.png, demo_entrada.avi, demo_eco.avi"};
}

// ---------- Etapa 2: pipeline dual CPU (Mat) / OpenCL (UMat) ----------

// Fotogramas de la escena de demostración (persona en movimiento) reescalados al tamaño pedido.
vector<Mat> secuenciaDemo(Size tam, int n){
    vector<Mat> fotogramas;
    for(int t = 60; t < 60 + n; t++){
        Mat r;
        resize(escenaDemo(t), r, tam, 0, 0, INTER_LINEAR);
        fotogramas.push_back(r);
    }
    return fotogramas;
}

string resumenEquivalencia(const Equivalencia &e){
    return "máx " + num(e.maxima, 0) + ", MAE " + num(e.mae, 4) + ", " + num(e.porcentajeMayor2, 3) + " % > 2, PSNR " +
           (std::isinf(e.psnr) ? string("inf") : num(e.psnr, 1)) + " dB";
}

string modoOpenCL(){
    return ocl::useOpenCL() ? "OpenCL activo (" + ocl::Device::getDefault().name() + ")" : "sin OpenCL: la ruta UMat corre en CPU";
}

string lineaQueEmpieza(const string &texto, const string &prefijo){
    istringstream lineas(texto);
    string linea;
    while(getline(lineas, linea)){
        if(linea.rfind(prefijo, 0) == 0){
            return linea;
        }
    }
    return "(no aparece \"" + prefijo + "\")";
}

// Diferencia media entre el vídeo exportado y el núcleo CPU en memoria (como en T25).
double diferenciaConNucleo(const string &entrada, const string &exportadoRuta, int &comparados){
    VideoCapture original(entrada), exportado(exportadoRuta);
    EcoBoceto nucleo;
    Mat fo, fe;
    double suma = 0;
    comparados = 0;
    while(original.read(fo) && exportado.read(fe)){
        suma += diferenciaMedia(nucleo.procesar(fo), fe);
        comparados++;
    }
    return comparados > 0 ? suma / comparados : 999;
}

Resultado T26(){
    string dispositivo = describirOpenCL();
    if(!ocl::useOpenCL()){
        return {77, "un dispositivo OpenCL activo", "OpenCL " + dispositivo, ""};
    }
    vector<Mat> fotogramas = secuenciaDemo(Size(640, 480), 40);
    ParametrosEco porDefecto, soloEco;
    soloEco.boceto = false;
    Equivalencia boceto = compararPipelines(fotogramas, porDefecto, 40);
    Equivalencia eco = compararPipelines(fotogramas, soloEco, 40);
    Mat dif, evidencia;
    absdiff(boceto.salidaCPU, boceto.salidaOpenCL, dif);
    dif.convertTo(dif, CV_8U, 50); // x50 para ver dónde están las diferencias
    hconcat(vector<Mat>{boceto.salidaCPU, boceto.salidaOpenCL, dif}, evidencia);
    imwrite(archivo("T26_cpu_opencl_diferencia_x50.png"), evidencia);
    string etapas;
    for(size_t j = 0; j < boceto.etapas.size(); j++){
        etapas += (j ? " / " : "") + num(boceto.etapas[j], j == 4 ? 4 : 0);
    }
    bool ok = eco.maxima <= 1 && boceto.mae <= 0.1 && boceto.porcentajeMayor2 <= 0.1 && boceto.psnr >= 50;
    return {ok ? 0 : 1,
            "OpenCL activo; 40 fotogramas 640x480 con los parámetros de la aplicación. Solo eco: diferencia máxima <= 1 "
            "(redondeo final). Con boceto: MAE <= 0,1 niveles, <= 0,1 % de valores con diferencia > 2 y PSNR >= 50 dB",
            dispositivo + "; solo eco: " + resumenEquivalencia(eco) + "; boceto: " + resumenEquivalencia(boceto) +
                "; máx. por etapa (gris/CLAHE/mediana/bilateral/DoG/trazo/boceto/salida) = " + etapas,
            "T26_cpu_opencl_diferencia_x50.png (CPU | OpenCL | diferencia x50)"};
}

Resultado T27(){
    describirOpenCL();
    vector<Size> tamanos = {Size(320, 240), Size(641, 479), Size(1280, 720), Size(1920, 1080)};
    int correctos = 0;
    string observado;
    for(Size tam : tamanos){
        Equivalencia e = compararPipelines(secuenciaDemo(tam, 15), ParametrosEco(), 15);
        bool ok = e.salidaCPU.size() == tam && e.salidaOpenCL.size() == tam && e.salidaOpenCL.type() == CV_8UC3 &&
                  e.mae <= 0.1 && e.porcentajeMayor2 <= 0.1;
        correctos += ok;
        observado += (observado.empty() ? "" : "; ") + to_string(tam.width) + "x" + to_string(tam.height) + ": " +
                     resumenEquivalencia(e) + (ok ? "" : " (FALLA)");
    }
    return {correctos == (int)tamanos.size() ? 0 : 1,
            "4 tamaños (320x240, 641x479 impar y no múltiplo de las 8x8 teselas de CLAHE, 1280x720, 1920x1080), 15 "
            "fotogramas cada uno: salida del tamaño de la entrada en los dos pipelines, MAE <= 0,1 y <= 0,1 % de valores "
            "con diferencia > 2",
            modoOpenCL() + ". " + observado, ""};
}

Resultado T28(){
    describirOpenCL();
    EcoBoceto cpu;
    EcoBocetoOCL gpu;
    vector<Mat> fotogramas = secuenciaDemo(Size(640, 480), 40);
    // Un cambio cada 8 fotogramas, el mismo en los dos pipelines (como al mover las barritas durante el vídeo).
    vector<function<void(ParametrosEco &)>> cambios = {
        [](ParametrosEco &p){ p.kernelPropio = 31; },
        [](ParametrosEco &p){ p.kernelPropio = 3; p.bilateral = 25; },
        [](ParametrosEco &p){ p.bilateral = 0; p.mediana = 15; }, // mediana 15: sin versión OpenCL, cae a la CPU
        [](ParametrosEco &p){ p.mediana = 1; p.clahe = 0; p.morfologia = 15; },
        [](ParametrosEco &p){ p.capas = 9; p.separacion = 10; },  // búfer de 81 fotogramas
        [](ParametrosEco &p){ p.boceto = false; },                // reinicia el búfer
        [](ParametrosEco &p){ p.boceto = true; p.capas = 1; },
        [](ParametrosEco &p){ p.efectoActivo = false; },
        [](ParametrosEco &p){ p.efectoActivo = true; p.color = 100; p.pesoActual = 0; },
    };
    ParametrosEco p;
    UMat entrada;
    Mat a, b;
    double peorMAE = 0;
    int fallos = 0, fotograma = 0;
    for(size_t c = 0; c <= cambios.size(); c++){
        if(c > 0){
            cambios[c - 1](p);
        }
        for(int i = 0; i < 8; i++, fotograma++){
            static_cast<ParametrosEco &>(cpu) = p;
            static_cast<ParametrosEco &>(gpu) = p;
            const Mat &f = fotogramas[fotograma % fotogramas.size()];
            f.copyTo(entrada);
            a = cpu.procesar(f);
            gpu.procesar(entrada).copyTo(b);
            bool tamOk = a.size() == f.size() && b.size() == f.size() && a.type() == CV_8UC3 && b.type() == CV_8UC3;
            double mae = tamOk ? diferenciaMedia(a, b) : 999;
            peorMAE = std::max(peorMAE, mae);
            fallos += !tamOk || cpu.buffer.size() != gpu.buffer.size() || (int)gpu.buffer.size() > gpu.capacidadBuffer() ||
                      mae > 0.5;
        }
    }
    return {fallos == 0 ? 0 : 1,
            "80 fotogramas con 9 cambios de parámetros (kernel 3..31, bilateral 0..25, mediana 1..15, morfología, CLAHE, "
            "capas y separación, boceto y efecto): mismo tamaño y mismo búfer en CPU y OpenCL, sin excepciones, "
            "diferencia media <= 0,5 niveles en cada fotograma",
            modoOpenCL() + ". Fotogramas con fallos = " + to_string(fallos) + "; peor diferencia media = " + num(peorMAE, 4),
            ""};
}

Resultado T29(){
    // A) Mismo proceso con OpenCL apagado: la T-API ejecuta las funciones de CPU sobre los UMat.
    ocl::setUseOpenCL(false);
    bool apagado = !ocl::useOpenCL();
    Equivalencia e = compararPipelines(secuenciaDemo(Size(640, 480), 20), ParametrosEco(), 20);
    ocl::setUseOpenCL(true);
    // B) La aplicación sin dispositivo OpenCL (OPENCV_OPENCL_DEVICE=disabled) y con --opencl: avisa y sigue.
    string entrada = archivo("demo_entrada.avi"), salidaRuta = archivo("demo_umat_sin_opencl.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto [codigo, texto] = ejecutar("OPENCV_OPENCL_DEVICE=disabled " +
                                    comandoApp(comillas(entrada) + " --sin-ventanas --opencl --salida " + comillas(salidaRuta)));
    bool avisa = texto.find("OpenCL: no disponible") != string::npos && texto.find("AVISO: sin OpenCL") != string::npos;
    int fotogramas = fotogramasProcesados(texto), comparados = 0;
    double difMedia = diferenciaConNucleo(entrada, salidaRuta, comparados);
    bool ok = apagado && e.maxima == 0 && codigo == 0 && avisa && fotogramas == FOTOGRAMAS_DEMO &&
              comparados == FOTOGRAMAS_DEMO && difMedia <= 3.0;
    return {ok ? 0 : 1,
            "con ocl::setUseOpenCL(false) la ruta UMat da lo mismo que Mat (diferencia máxima 0); la aplicación con "
            "OPENCV_OPENCL_DEVICE=disabled y --opencl avisa, termina con código 0, procesa los 170 fotogramas y exporta "
            "lo mismo que el núcleo CPU (diferencia media <= 3, pérdida MJPG)",
            string("OpenCL apagado = ") + (apagado ? "sí" : "NO") + "; UMat vs Mat: " + resumenEquivalencia(e) +
                "; app: código " + to_string(codigo) + ", " + lineaQueEmpieza(texto, "OpenCL:") + ", aviso " +
                (avisa ? "sí" : "NO") + ", fotogramas = " + to_string(fotogramas) + ", diferencia media = " + num(difMedia, 2),
            "demo_entrada.avi, demo_umat_sin_opencl.avi"};
}

Resultado T30(){
    describirOpenCL();
    EcoBoceto cpu;
    EcoBocetoOCL gpu;
    cpu.capas = gpu.capas = 9;
    cpu.separacion = gpu.separacion = 10; // búfer máximo: 81 fotogramas
    vector<Mat> fotogramas = secuenciaDemo(Size(640, 480), 40);
    UMat entrada, salida;
    double ram200 = 0, ram400 = 0, vram200 = -1, vram400 = -1;
    int bufferIncorrecto = 0;
    for(int t = 1; t <= 400; t++){
        const Mat &f = fotogramas[t % fotogramas.size()];
        cpu.procesar(f);
        f.copyTo(entrada);
        salida = gpu.procesar(entrada);
        ocl::finish();
        int esperado = std::min(t, 81);
        bufferIncorrecto += (int)gpu.buffer.size() != esperado || (int)cpu.buffer.size() != esperado;
        if(t == 200){
            ram200 = memoriaRAMMB();
            vram200 = consultarGPU().memoriaMB;
        }else if(t == 400){
            ram400 = memoriaRAMMB();
            vram400 = consultarGPU().memoriaMB;
        }
    }
    bool hayVRAM = ocl::useOpenCL() && vram200 >= 0 && vram400 >= 0;
    bool ok = bufferIncorrecto == 0 && ram400 - ram200 <= 16 && (!hayVRAM || vram400 - vram200 <= 16);
    return {ok ? 0 : 1,
            "400 fotogramas 640x480 con 9 capas cada 10 (búfer de 81): el búfer crece hasta 81 y se queda ahí en CPU y "
            "OpenCL; entre el fotograma 200 y el 400 la RAM y la VRAM del proceso crecen <= 16 MB (una fuga de un "
            "fotograma por iteración sumaría >= 184 MB)",
            modoOpenCL() + ". Fotogramas con búfer incorrecto = " + to_string(bufferIncorrecto) + "; RAM " + num(ram200, 1) +
                " -> " + num(ram400, 1) + " MB; VRAM " +
                (hayVRAM ? num(vram200, 0) + " -> " + num(vram400, 0) + " MB" : string("no medible (sin nvidia-smi u OpenCL)")),
            ""};
}

Resultado T31(){
    string dispositivo = describirOpenCL();
    if(!ocl::useOpenCL()){
        return {77, "un dispositivo OpenCL activo", "OpenCL " + dispositivo, ""};
    }
    string entrada = archivo("demo_entrada.avi"), salidaRuta = archivo("demo_eco_opencl.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto [codigo, texto] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas --opencl --salida " + comillas(salidaRuta)));
    if(codigo != 0){
        return {1, "la aplicación procesa con --opencl", "código " + to_string(codigo) + "; " + lineaError(texto), ""};
    }
    bool anuncia = texto.find("Pipeline: OpenCL (UMat)") != string::npos &&
                   texto.find("OpenCL: " + ocl::Device::getDefault().name()) != string::npos;
    string rendimiento = lineaQueEmpieza(texto, "Rendimiento OpenCL"), memoria = lineaQueEmpieza(texto, "Memoria:");
    int fotogramas = fotogramasProcesados(texto), comparados = 0;
    double difMedia = diferenciaConNucleo(entrada, salidaRuta, comparados);
    bool ok = anuncia && rendimiento.rfind("Rendimiento", 0) == 0 && memoria.rfind("Memoria", 0) == 0 &&
              fotogramas == FOTOGRAMAS_DEMO && comparados == FOTOGRAMAS_DEMO && difMedia <= 3.0;
    return {ok ? 0 : 1,
            "con --opencl la aplicación anuncia el dispositivo, procesa los 170 fotogramas, imprime tiempos y memoria y "
            "exporta lo mismo que el núcleo CPU en memoria (diferencia media <= 3, pérdida MJPG)",
            string("dispositivo anunciado: ") + (anuncia ? "sí" : "NO") + "; fotogramas = " + to_string(fotogramas) +
                "; diferencia media = " + num(difMedia, 2) + "; \"" + rendimiento + "\"; \"" + memoria + "\"",
            "demo_entrada.avi, demo_eco_opencl.avi"};
}

int main(int argc, char *argv[]){
    if(argc < 2){
        cerr << "Uso: ./pruebas.bin <ruta de vision.bin> [T01..T31]" << endl;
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
        {"T17", "Eco: pesos normalizados, peso del fotograma actual y preset de referencia", T17},
        {"T18", "Eco: cada capa es el fotograma t - k*Delta y el búfer queda acotado", T18},
        {"T19", "Eco: el fondo estático se conserva y el ruido se reduce", T19},
        {"T20", "Eco: composición exacta y opacidad w_k de cada copia", T20},
        {"T21", "Kernel propio DoG: suma cero, simetría y signo en un borde", T21},
        {"T22", "Cuatro filtros diferenciables: CLAHE, mediana, bilateral y morfología", T22},
        {"T23", "Boceto por fotograma y luego eco; interruptores de boceto y efecto", T23},
        {"T24", "Eco: parámetros extremos y entradas raras sin accesos inválidos", T24},
        {"T25", "Modo eco en la aplicación: exporta lo mismo que el núcleo", T25},
        {"T26", "OpenCL: dispositivo activo y salida equivalente a la CPU", T26},
        {"T27", "Pipeline dual con distintos tamaños de imagen (incluido uno impar)", T27},
        {"T28", "Cambios de parámetros en marcha: CPU y OpenCL siguen iguales", T28},
        {"T29", "Sin OpenCL: la ruta UMat cae a la CPU y la aplicación avisa y sigue", T29},
        {"T30", "Memoria e historial estables con OpenCL (400 fotogramas, búfer de 81)", T30},
        {"T31", "Aplicación con --opencl: anuncia el dispositivo y exporta lo mismo que la CPU", T31},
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
