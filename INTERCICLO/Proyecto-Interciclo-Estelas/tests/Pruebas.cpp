// tests/Pruebas.cpp
// Pruebas automáticas de los dos modos. No necesitan cámara, monitor ni internet:
// todos los fotogramas se generan aquí con cv::Mat.
//   - T01–T16: modo siluetas (GeneradorEstelas, interciclo).
//   - T17–T25: modo eco temporal con boceto (EcoBoceto, Etapa 1 del integrador).
//   - T26–T31: pipeline dual CPU (Mat) / OpenCL (UMat) (Etapa 2). Sin OpenCL, T26 y T31 quedan omitidas.
//   - T32–T39: vista 3D con cv::viz (Etapa 3), dibujada fuera de pantalla con EGL. Sin viz o sin render, quedan omitidas.
//   - T45: peso del kernel DoG (Etapa 5).
//   - T40–T44: capa nativa de la app Android (ProcesadorAndroid, Etapa 4) compilada en el escritorio. El puente JNI y el
//     ciclo de vida se prueban en Android: android/app/src/androidTest.
//   - Escena simple: fondo uniforme + rectángulo que avanza en horizontal (con ruido de sensor).
//   - Escena de demostración: fondo con textura + persona esquemática que esquiva proyectiles virtuales.
//
// Uso:  ./pruebas.bin <ruta de vision.bin> [T01..T45]
//       Sin identificador ejecuta todas y escribe pruebas_salida/reporte.md
// Código de salida: 0 = PASA, 1 = FALLA, 77 = OMITIDA (CTest la muestra como "Skipped").

#include "Utilidades.hpp"
#include "EcoBoceto.hpp"
#include "Rendimiento.hpp"
#include "Vista3D.hpp"
#include "ProcesadorAndroid.hpp" // android/app/src/main/cpp (Etapa 4)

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
#ifdef CON_VISTA_3D
#include <opencv2/viz.hpp> // T37 compara la pose de la cámara con viz::makeCameraPose
#endif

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

// ---------- Etapa 3: vista 3D (cv::viz / VTK), dibujada fuera de pantalla con EGL ----------

const Size TAM_VENTANA_PRUEBA(640, 480);

// Motivo por el que no hay render 3D real en esta sesión ("" si lo hay). Se comprueba una vez dibujando un plano blanco.
string motivoSinRender3D(){
    static string motivo = "?";
    if(motivo != "?"){
        return motivo;
    }
    if(!Vista3D::disponible()){
        return motivo = "este OpenCV no tiene el módulo viz";
    }
    Vista3D v("comprobacion-render", TAM_VENTANA_PRUEBA, true);
    v.mostrar(Mat(48, 64, CV_8UC3, Scalar::all(255)), Vista3D::PLANO, 0);
    Mat c = v.captura();
    bool ok = c.size() == TAM_VENTANA_PRUEBA && c.at<Vec3b>(c.rows / 2, c.cols / 2) == Vec3b(255, 255, 255);
    return motivo = ok ? "" : "VTK no pudo dibujar fuera de pantalla (sin EGL o sin GPU)";
}

Resultado omitidaSinRender(){
    return {77, "render 3D real fuera de pantalla", motivoSinRender3D(), ""};
}

// Cuatro esquinas del objeto plano en el mundo, para un giro dado.
vector<Point2d> esquinasProyectadas(Vista3D &v, Size imagen, double angulo){
    vector<Point2d> p;
    for(Vec2d st : {Vec2d(0, 0), Vec2d(1, 0), Vec2d(1, 1), Vec2d(0, 1)}){
        p.push_back(proyectar(v.intrinsecos(), v.camara(), poseObjeto(angulo) * puntoLocal(st, tamPlano(imagen))));
    }
    return p;
}

// Esquinas del plano blanco en una captura: en un cuadrilátero convexo poco inclinado son los puntos extremos de x + y
// y de x - y. Solo usa core e imgproc básico, así que funciona igual con OpenCV 4.14 y 5.0.
vector<Point2d> esquinasDetectadas(const Mat &captura){
    Mat blanco;
    inRange(captura, Scalar(200, 200, 200), Scalar(255, 255, 255), blanco); // los ejes de color no cuentan
    vector<Point> puntos;
    findNonZero(blanco, puntos);
    if(puntos.empty()){
        return {};
    }
    Point arribaIzq = puntos[0], arribaDer = puntos[0], abajoDer = puntos[0], abajoIzq = puntos[0];
    for(const Point &q : puntos){
        arribaIzq = q.x + q.y < arribaIzq.x + arribaIzq.y ? q : arribaIzq;
        abajoDer = q.x + q.y > abajoDer.x + abajoDer.y ? q : abajoDer;
        arribaDer = q.x - q.y > arribaDer.x - arribaDer.y ? q : arribaDer;
        abajoIzq = q.x - q.y < abajoIzq.x - abajoIzq.y ? q : abajoIzq;
    }
    return {arribaIzq, arribaDer, abajoDer, abajoIzq};
}

// Mayor distancia entre cada esquina proyectada y la detectada más cercana (px); -1 si no hay 4 esquinas.
double errorEsquinas(const vector<Point2d> &proyectadas, const vector<Point2d> &detectadas){
    if(detectadas.size() != 4){
        return -1;
    }
    double peor = 0;
    for(const Point2d &p : proyectadas){
        double cercana = 1e9;
        for(const Point2d &d : detectadas){
            cercana = std::min(cercana, norm(p - d));
        }
        peor = std::max(peor, cercana);
    }
    return peor;
}

Resultado T32(){
    if(!Vista3D::disponible()){
        return {77, "OpenCV con el módulo viz", "este OpenCV no tiene viz", ""};
    }
    Vista3D v("T32", TAM_VENTANA_PRUEBA, true);
    v.mostrar(Mat(48, 64, CV_8UC3, Scalar::all(255)), Vista3D::PLANO, 0);
    Mat c = v.captura();
    imwrite(archivo("T32_render.png"), c);
    bool tamOk = c.size() == TAM_VENTANA_PRUEBA;
    Vec3b centro = tamOk ? c.at<Vec3b>(c.rows / 2, c.cols / 2) : Vec3b(), esquina = tamOk ? c.at<Vec3b>(3, 3) : Vec3b();
    bool ok = tamOk && centro == Vec3b(255, 255, 255) && esquina == Vec3b(25, 25, 25);
    return {ok ? 0 : 1,
            "viz disponible; una ventana VTK fuera de pantalla de 640x480 dibuja el plano con la textura blanca en el centro "
            "y el fondo (25, 25, 25) en la esquina",
            "VTK " + Vista3D::versionVTK() + "; captura " + to_string(c.cols) + "x" + to_string(c.rows) + "; centro (" +
                to_string(centro[0]) + ", " + to_string(centro[1]) + ", " + to_string(centro[2]) + "); esquina (" +
                to_string(esquina[0]) + ", " + to_string(esquina[1]) + ", " + to_string(esquina[2]) + ")",
            "T32_render.png"};
}

Resultado T33(){
    if(!motivoSinRender3D().empty()){
        return omitidaSinRender();
    }
    // Cuadrantes de colores: el centro de cada uno se lleva por píxel -> (s, t) -> punto local -> pantalla (pinhole) y en
    // ese píxel de la captura debe estar su color. Comprueba a la vez el mapeo de la textura, el BGR y la orientación.
    Mat img(240, 320, CV_8UC3);
    img(Rect(0, 0, 160, 120)).setTo(Scalar(0, 0, 255));      // arriba-izq.: rojo
    img(Rect(160, 0, 160, 120)).setTo(Scalar(0, 255, 0));    // arriba-der.: verde
    img(Rect(0, 120, 160, 120)).setTo(Scalar(255, 0, 0));    // abajo-izq.: azul
    img(Rect(160, 120, 160, 120)).setTo(Scalar(255, 255, 255));
    Vista3D v("T33", TAM_VENTANA_PRUEBA, true);
    v.mostrar(img, Vista3D::PLANO, 0);
    Mat c = v.captura();
    imwrite(archivo("T33_plano_cuadrantes.png"), c);
    struct Caso{ Point2d pixel; Vec3b color; string nombre; };
    vector<Caso> casos = {{{80, 60}, {0, 0, 255}, "rojo"}, {{240, 60}, {0, 255, 0}, "verde"},
                          {{80, 180}, {255, 0, 0}, "azul"}, {{240, 180}, {255, 255, 255}, "blanco"}};
    int aciertos = 0;
    string observado;
    for(const Caso &k : casos){
        Point2d p = proyectar(v.intrinsecos(), v.camara(), puntoLocal(coordTextura(k.pixel, img.size()), tamPlano(img.size())));
        Vec3b visto = c.at<Vec3b>(cvRound(p.y), cvRound(p.x));
        aciertos += norm(Vec3i(visto) - Vec3i(k.color), NORM_INF) <= 2;
        observado += k.nombre + " en (" + num(p.x, 0) + ", " + num(p.y, 0) + ") = (" + to_string(visto[0]) + ", " +
                     to_string(visto[1]) + ", " + to_string(visto[2]) + "); ";
    }
    return {aciertos == 4 ? 0 : 1,
            "el centro de cada cuadrante, proyectado con el modelo pinhole, cae sobre su color en la captura (±2): rojo "
            "arriba-izq., verde arriba-der., azul abajo-izq., blanco abajo-der.",
            observado + "aciertos " + to_string(aciertos) + "/4", "T33_plano_cuadrantes.png"};
}

Resultado T34(){
    if(!motivoSinRender3D().empty()){
        return omitidaSinRender();
    }
    // Cada fotograma i es de un color que codifica i (B = i, G = 255 - i). Tras cada actualización, el centro de la
    // captura debe tener exactamente ese color: ningún fotograma se pierde, se repite ni llega fuera de orden. El objeto
    // cambia de plano a prisma y de vuelta (la escena se rehace).
    Vista3D v("T34", TAM_VENTANA_PRUEBA, true);
    int n = 120, errores = 0, primerError = -1;
    for(int i = 0; i < n; i++){
        Mat f(240, 320, CV_8UC3, Scalar(i, 255 - i, 128));
        v.mostrar(f, (i / 40) % 2 == 1 ? Vista3D::PRISMA : Vista3D::PLANO, 0);
        Vec3b centro = v.captura().at<Vec3b>(TAM_VENTANA_PRUEBA.height / 2, TAM_VENTANA_PRUEBA.width / 2);
        if(centro != Vec3b(i, 255 - i, 128)){
            errores++;
            primerError = primerError < 0 ? i : primerError;
        }
    }
    return {errores == 0 ? 0 : 1,
            "120 fotogramas (40 en el plano, 40 en el prisma, 40 en el plano): el color decodificado en la captura es el del "
            "fotograma recién enviado, en orden",
            "fotogramas con otro color = " + to_string(errores) + (primerError >= 0 ? " (el primero, " + to_string(primerError) + ")" : ""),
            ""};
}

Resultado T35(){
    if(!motivoSinRender3D().empty()){
        return omitidaSinRender();
    }
    string dispositivo = describirOpenCL();
    if(!ocl::useOpenCL()){
        return {77, "un dispositivo OpenCL activo", "OpenCL " + dispositivo, ""};
    }
    string entrada = archivo("demo_entrada.avi"), cpu3d = archivo("vista3d_cpu.avi"), ocl3d = archivo("vista3d_opencl.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto [codigoCPU, textoCPU] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas --salida-3d " + comillas(cpu3d)));
    auto [codigoOCL, textoOCL] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas --opencl --salida-3d " + comillas(ocl3d)));
    VideoCapture a(cpu3d), b(ocl3d);
    Mat fa, fb;
    int fotogramas = 0;
    double suma = 0;
    Rect zona(0, 0, TAM_VENTANA_PRUEBA.width * 2, 590); // sin las líneas de métricas de abajo, que dicen CPU u OpenCL
    while(a.read(fa) && b.read(fb)){
        suma += diferenciaMedia(fa(zona), fb(zona));
        if(fotogramas++ == 100){
            Mat par;
            hconcat(fa, fb, par);
            imwrite(archivo("T35_vista3d_cpu_opencl_t100.png"), par);
        }
    }
    double dif = fotogramas > 0 ? suma / fotogramas : 999;
    bool ok = codigoCPU == 0 && codigoOCL == 0 && textoOCL.find("Pipeline: OpenCL (UMat)") != string::npos &&
              fotogramas == FOTOGRAMAS_DEMO && dif <= 3.0;
    return {ok ? 0 : 1,
            "la aplicación exporta la vista 3D (plano, fuera de pantalla) con el pipeline CPU y con OpenCL: 170 fotogramas "
            "cada una y diferencia media <= 3 (redondeos de OpenCL y MJPG), es decir, la textura muestra la salida descargada "
            "de la VRAM",
            "códigos " + to_string(codigoCPU) + " / " + to_string(codigoOCL) + "; fotogramas comparados = " +
                to_string(fotogramas) + "; diferencia media = " + num(dif, 2) + "; \"" + lineaQueEmpieza(textoOCL, "Vista 3D (") + "\"",
            "T35_vista3d_cpu_opencl_t100.png, vista3d_cpu.avi, vista3d_opencl.avi"};
}

Resultado T36(){
    if(!motivoSinRender3D().empty()){
        return omitidaSinRender();
    }
    Vista3D v("T36", TAM_VENTANA_PRUEBA, true);
    vector<Mat> fotogramas = secuenciaDemo(Size(640, 480), 40);
    double ram300 = 0, ram600 = 0, vram300 = -1, vram600 = -1;
    for(int i = 1; i <= 600; i++){
        v.mostrar(fotogramas[i % fotogramas.size()], Vista3D::PRISMA, i * 1.5); // malla nueva en cada fotograma
        v.captura();
        if(i == 300){
            ram300 = memoriaRAMMB();
            vram300 = consultarGPU().memoriaMB;
        }else if(i == 600){
            ram600 = memoriaRAMMB();
            vram600 = consultarGPU().memoriaMB;
        }
    }
    bool hayVRAM = vram300 >= 0 && vram600 >= 0;
    bool ok = ram600 - ram300 <= 16 && (!hayVRAM || vram600 - vram300 <= 16);
    return {ok ? 0 : 1,
            "600 fotogramas 640x480 en el prisma girando (malla y textura nuevas en cada uno): entre el fotograma 300 y el 600 "
            "la RAM y la memoria del proceso en la GPU crecen <= 16 MB (una fuga de una textura por fotograma sumaría >= 276 MB)",
            "RAM " + num(ram300, 1) + " -> " + num(ram600, 1) + " MB; memoria en la GPU " +
                (hayVRAM ? num(vram300, 0) + " -> " + num(vram600, 0) + " MB" : string("no medible")),
            ""};
}

Resultado T37(){
    // a) Geometría: bases ortonormales directas, z hacia adentro y 8 esquinas compartidas por las caras.
    Size imagen(640, 480);
    int fallosGeometria = 0;
    for(const Cara &c : carasPrisma(imagen)){
        Matx33d R = c.pose.rotation();
        fallosGeometria += norm(R.t() * R - Matx33d::eye()) > 1e-12 || fabs(determinant(R) - 1) > 1e-12 ||
                           Vec3d(R(0, 2), R(1, 2), R(2, 2)).dot(c.pose.translation()) >= 0;
    }
    Mat vertices, coordTex, triangulos;
    mallaPrisma(imagen, vertices, coordTex, triangulos);
    vector<Vec3d> distintos;
    for(int i = 0; i < vertices.cols; i++){
        Vec3d p = vertices.at<Vec3d>(0, i);
        if(none_of(distintos.begin(), distintos.end(), [&](const Vec3d &q){ return norm(p - q) < 1e-9; })){
            distintos.push_back(p);
        }
    }
    fallosGeometria += distintos.size() != 8 || triangulos.total() != 48;
    // b) Giro: R_y(90°) lleva x a -z y conserva y.
    Vec3d x90 = poseObjeto(90) * Vec3d(1, 0, 0), y90 = poseObjeto(90) * Vec3d(0, 1, 0);
    fallosGeometria += norm(x90 - Vec3d(0, 0, -1)) > 1e-12 || norm(y90 - Vec3d(0, 1, 0)) > 1e-12;
    string observado = "bases incorrectas o giro incorrecto = " + to_string(fallosGeometria) + "; vértices distintos = " +
                       to_string(distintos.size()) + "/8";
#ifdef CON_VISTA_3D
    double difPoseCamara = 0; // nuestra poseCamara = viz::makeCameraPose
    for(Vec3d pos : {Vec3d(0, 0, -6.6), Vec3d(6, -4.5, -9.5), Vec3d(-3, 2, 5)}){
        difPoseCamara = std::max(difPoseCamara, norm(poseCamara(pos, {0, 0, 0}, {0, 1, 0}).matrix -
                                                     viz::makeCameraPose(pos, {0, 0, 0}, {0, 1, 0}).matrix, NORM_INF));
    }
    fallosGeometria += difPoseCamara > 1e-12;
    observado += "; |poseCamara - viz::makeCameraPose| = " + cientifico(difPoseCamara);
#endif
    if(!motivoSinRender3D().empty()){
        return {fallosGeometria == 0 ? 0 : 1, "geometría de las caras, giro y pose de la cámara (sin render: " +
                motivoSinRender3D() + ")", observado, ""};
    }
    // c) Proyección: las esquinas del plano proyectadas con K y la pose de la cámara de VTK coinciden con las del render.
    Vista3D v("T37", TAM_VENTANA_PRUEBA, true);
    Mat blanco(imagen, CV_8UC3, Scalar::all(255));
    struct Vista{ string nombre; double angulo; bool oblicua; };
    double peor = 0;
    string errores;
    for(const Vista &vista : {Vista{"frontal", 0, false}, Vista{"objeto girado 35 grados", 35, false},
                              Vista{"camara oblicua", 0, true}}){
        v.mostrar(blanco, Vista3D::PLANO, vista.angulo);
        if(vista.oblicua){
            v.fijarCamara(poseCamara({3, -2, -6}, {0, 0, 0}, {0, 1, 0}));
        }
        Mat c = v.captura();
        vector<Point2d> proyectadas = esquinasProyectadas(v, imagen, vista.angulo), detectadas = esquinasDetectadas(c);
        double e = errorEsquinas(proyectadas, detectadas);
        Mat evidencia = c.clone(); // amarillo: esquinas proyectadas con el modelo pinhole; celeste: detectadas en el render
        for(const Point2d &q : proyectadas){
            circle(evidencia, q, 7, Scalar(0, 255, 255), 2);
        }
        for(const Point2d &q : detectadas){
            drawMarker(evidencia, q, Scalar(255, 255, 0), MARKER_CROSS, 14, 2);
        }
        imwrite(archivo("T37_" + to_string((int)vista.angulo) + (vista.oblicua ? "_oblicua" : "") + ".png"), evidencia);
        peor = e < 0 ? 1e9 : std::max(peor, e);
        errores += vista.nombre + " " + (e < 0 ? string("sin 4 esquinas") : num(e, 2) + " px") + "; ";
    }
    bool ok = fallosGeometria == 0 && peor <= 3;
    return {ok ? 0 : 1,
            "caras: R ortonormal con det = +1 y z hacia adentro, 8 vértices distintos; R_y(90°) correcto; poseCamara = "
            "viz::makeCameraPose; las 4 esquinas del plano proyectadas (pinhole con K y la pose de VTK) a <= 3 px de las "
            "detectadas en el render, en 3 vistas",
            observado + "; error de proyección: " + errores, "T37_*.png"};
}

Resultado T38(){
    if(!motivoSinRender3D().empty()){
        return omitidaSinRender();
    }
    Mat f = secuenciaDemo(Size(640, 480), 1)[0];
    double ram3 = 0, ram10 = 0, vram3 = -1, vram10 = -1;
    int capturasVacias = 0;
    for(int k = 1; k <= 10; k++){
        {
            Vista3D v("T38-" + to_string(k), TAM_VENTANA_PRUEBA, true);
            for(int i = 0; i < 5; i++){
                v.mostrar(f, k % 2 ? Vista3D::PRISMA : Vista3D::PLANO, i * 10.0);
                capturasVacias += v.captura().empty();
            }
        } // aquí se destruye la ventana: se liberan su contexto OpenGL, la textura y los widgets
        if(k == 3){
            ram3 = memoriaRAMMB();
            vram3 = consultarGPU().memoriaMB;
        }else if(k == 10){
            ram10 = memoriaRAMMB();
            vram10 = consultarGPU().memoriaMB;
        }
    }
    bool hayVRAM = vram3 >= 0 && vram10 >= 0;
    bool ok = capturasVacias == 0 && ram10 - ram3 <= 16 && (!hayVRAM || vram10 - vram3 <= 16);
    return {ok ? 0 : 1,
            "10 veces: crear la vista 3D, dibujar 5 fotogramas y destruirla. Sin errores ni capturas vacías; entre la vuelta 3 "
            "y la 10 la RAM y la memoria en la GPU crecen <= 16 MB",
            "capturas vacías = " + to_string(capturasVacias) + "; RAM " + num(ram3, 1) + " -> " + num(ram10, 1) +
                " MB; memoria en la GPU " + (hayVRAM ? num(vram3, 0) + " -> " + num(vram10, 0) + " MB" : string("no medible")),
            ""};
}

Resultado T39(){
    if(!motivoSinRender3D().empty()){
        return omitidaSinRender();
    }
    string entrada = archivo("demo_entrada.avi"), salida3d = archivo("demo_prisma_3d.avi");
    if(!generarVideoDemo(entrada)){
        return SIN_CODEC;
    }
    auto [codigo, texto] = ejecutar(comandoApp(comillas(entrada) + " --sin-ventanas --objeto prisma --giro 30 --salida-3d " +
                                               comillas(salida3d)));
    VideoCapture video3d(salida3d);
    int fotogramas = 0, conObjeto = 0;
    Mat f, f60, f120;
    while(video3d.read(f)){
        Mat gris;
        cvtColor(f, gris, COLOR_BGR2GRAY);
        conObjeto += countNonZero(gris > 100) > (int)(f.total() / 20); // el prisma (papel blanco) ocupa más del 5 % de la vista
        if(fotogramas == 60){
            f60 = f.clone();
        }else if(fotogramas == 120){
            f120 = f.clone();
        }
        fotogramas++;
    }
    double cambio = f60.empty() || f120.empty() ? 0 : diferenciaMedia(f60, f120);
    if(!f120.empty()){
        imwrite(archivo("T39_prisma_t120.png"), f120);
    }
    bool ok = codigo == 0 && texto.find("Vista 3D: fuera de pantalla") != string::npos &&
              fotogramasProcesados(texto) == FOTOGRAMAS_DEMO && fotogramas == FOTOGRAMAS_DEMO &&
              video3d.get(CAP_PROP_FRAME_WIDTH) == 1280 && conObjeto == FOTOGRAMAS_DEMO && cambio > 1;
    return {ok ? 0 : 1,
            "con un vídeo de archivo y sin cámara ni ventanas, la aplicación dibuja el prisma girando fuera de pantalla y "
            "exporta 170 fotogramas de 1280x720; en todos se ve el objeto y la escena cambia entre el fotograma 60 y el 120",
            "código " + to_string(codigo) + "; fotogramas procesados = " + to_string(fotogramasProcesados(texto)) +
                "; fotogramas 3D = " + to_string(fotogramas) + " de " + num(video3d.get(CAP_PROP_FRAME_WIDTH), 0) + "x" +
                num(video3d.get(CAP_PROP_FRAME_HEIGHT), 0) + "; con objeto visible = " + to_string(conObjeto) +
                "; cambio medio 60 -> 120 = " + num(cambio, 1) + "; \"" + lineaQueEmpieza(texto, "Vista 3D (") + "\"",
            "T39_prisma_t120.png, demo_prisma_3d.avi"};
}

// ---------- Etapa 4: capa nativa de la app Android (ProcesadorAndroid), probada en el escritorio ----------
// El puente JNI y el ciclo de vida se prueban en Android (android/app/src/androidTest): aquí, la lógica en C++.

// Procesa un fotograma BGR convertido a RGBA, como lo entrega la cámara de Android.
Mat procesarComoAndroid(ProcesadorAndroid &p, const Mat &bgr, const vector<int> &parametros){
    Mat rgba, salida;
    cvtColor(bgr, rgba, COLOR_BGR2RGBA);
    p.fijarParametros(parametros);
    p.procesar(rgba, salida);
    return salida;
}

Resultado T40(){
    vector<Mat> fotos = secuenciaDemo(Size(640, 480), 40);
    ProcesadorAndroid p;
    EcoBoceto nucleo;
    vector<int> par = p.parametros();
    double peor = 0;
    Mat salida, esperado;
    for(const Mat &f : fotos){
        salida = procesarComoAndroid(p, f, par);
        cvtColor(nucleo.procesar(f), esperado, COLOR_BGR2RGBA);
        peor = std::max(peor, norm(salida, esperado, NORM_INF));
    }
    bool formatoOk = salida.type() == CV_8UC4 && salida.size() == Size(640, 480);
    Mat rgba;
    cvtColor(fotos.back(), rgba, COLOR_BGR2RGBA);
    par[P_VISTA] = VISTA_ORIGINAL;
    double original = norm(procesarComoAndroid(p, fotos.back(), par), rgba, NORM_INF);
    bool vistasOk = true;
    const char *nombres[] = {"T40_estelas.png", "T40_original.png", "T40_lado_a_lado.png", "T40_etapas.png"};
    for(int v = VISTA_ESTELAS; v <= VISTA_ETAPAS; v++){
        par[P_VISTA] = v;
        Mat vista = procesarComoAndroid(p, fotos.back(), par), bgr;
        vistasOk = vistasOk && vista.size() == Size(640, 480) && vista.type() == CV_8UC4;
        cvtColor(vista, bgr, COLOR_RGBA2BGR);
        imwrite(archivo(nombres[v]), bgr);
    }
    bool ok = peor == 0 && formatoOk && original == 0 && vistasOk;
    return {ok ? 0 : 1,
            "40 fotogramas 640x480 en RGBA (como los entrega la cámara de Android), parámetros por defecto: la salida de la "
            "capa nativa es idéntica (diferencia máxima 0) a EcoBoceto con el mismo BGR, en RGBA de 8 bits y del mismo "
            "tamaño; la vista Original devuelve la entrada exacta y las 4 vistas miden 640x480",
            "diferencia máxima con el núcleo = " + num(peor, 0) + "; formato " + (formatoOk ? "RGBA 640x480" : "INCORRECTO") +
                "; vista Original vs entrada = " + num(original, 0) + "; vistas " + (vistasOk ? "640x480" : "INCORRECTAS"),
            "T40_estelas.png, T40_original.png, T40_lado_a_lado.png, T40_etapas.png"};
}

Resultado T41(){
    ProcesadorAndroid p;
    vector<int> par = p.parametros();
    bool porDefecto = par.size() == N_PARAMETROS && par[P_CAPAS] == 5 && par[P_SEPARACION] == 2 && par[P_KERNEL] == 11 &&
                      par[P_OPENCL] == 0 && par[P_VISTA] == VISTA_ESTELAS && par[P_PESO_DOG] == 10;
    bool rechaza = false;
    try{
        p.fijarParametros(vector<int>(3));
    }catch(const cv::Exception &){
        rechaza = true; // en la app llega a Java como excepción
    }
    vector<int> raros = par;
    raros[P_KERNEL] = 12;
    raros[P_MEDIANA] = 100;
    raros[P_CAPAS] = -3;
    raros[P_PESO] = 500;
    raros[P_VISTA] = 9;
    raros[P_MODO] = -1;
    raros[P_PESO_DOG] = 999;
    p.fijarParametros(raros);
    vector<int> u = p.parametros();
    bool normaliza = u[P_KERNEL] == 13 && u[P_MEDIANA] == 15 && u[P_CAPAS] == 1 && u[P_PESO] == 100 &&
                     u[P_VISTA] == VISTA_ETAPAS && u[P_MODO] == MODO_ECO && u[P_PESO_DOG] == 50;

    // Historial: 9 capas cada 10 fotogramas = búfer de 81; 200 fotogramas no lo hacen crecer.
    vector<int> largo = par;
    largo[P_CAPAS] = 9;
    largo[P_SEPARACION] = 10;
    vector<Mat> fotos = secuenciaDemo(Size(320, 240), 50);
    for(int i = 0; i < 200; i++){
        procesarComoAndroid(p, fotos[i % fotos.size()], largo);
    }
    size_t bufer = p.cpu.buffer.size(), recientes = p.recientes.size();
    largo[P_OPENCL] = 1; // cambiar de pipeline reinicia el eco, como el trackbar OpenCL del escritorio
    p.fijarParametros(largo);
    bool reinicia = p.cpu.buffer.empty() && p.gpu.buffer.empty();
    procesarComoAndroid(p, fotos[0], largo);
    bool sigue = p.gpu.buffer.size() == 1;

    // Siluetas: al entrar empieza a calibrar el fondo; "Recapturar fondo" (P_FONDO + 1) vuelve a empezar.
    vector<int> sil = par;
    sil[P_MODO] = MODO_SILUETAS;
    p.fijarParametros(sil);
    int inicial = p.siluetas.cuentaCalibracion;
    for(int i = 0; i < 5; i++){
        procesarComoAndroid(p, fotos[i], sil);
    }
    int despues5 = p.siluetas.cuentaCalibracion;
    sil[P_FONDO] = 1;
    procesarComoAndroid(p, fotos[5], sil);
    int recaptura = p.siluetas.cuentaCalibracion;
    bool siluetasOk = inicial > ProcesadorAndroid::ESPERA_FONDO && despues5 == inicial - 5 && recaptura == inicial - 1;

    bool ok = porDefecto && rechaza && normaliza && bufer == 81 && recientes == ProcesadorAndroid::RECIENTES && reinicia &&
              sigue && siluetasOk;
    return {ok ? 0 : 1,
            "parámetros por defecto iguales al escritorio; un arreglo de tamaño equivocado lanza excepción; valores fuera de "
            "rango se normalizan (k 12 -> 13, mediana 100 -> 15, capas -3 -> 1, peso 500 -> 100, peso DoG 999 -> 50); con N = 9 y Delta = 10, "
            "200 fotogramas dejan el búfer en 81 y 30 recientes; cambiar a OpenCL reinicia el eco; en siluetas la "
            "calibración avanza un fotograma a la vez y Recapturar fondo la reinicia",
            string("por defecto ") + (porDefecto ? "sí" : "NO") + "; excepción " + (rechaza ? "sí" : "NO") + "; normalizados: k " +
                to_string(u[P_KERNEL]) + ", mediana " + to_string(u[P_MEDIANA]) + ", capas " + to_string(u[P_CAPAS]) +
                ", peso " + to_string(u[P_PESO]) + ", vista " + to_string(u[P_VISTA]) + ", peso DoG " +
                to_string(u[P_PESO_DOG]) + "; búfer " + to_string(bufer) +
                ", recientes " + to_string(recientes) + "; reinicio al cambiar de pipeline " + (reinicia && sigue ? "sí" : "NO") +
                "; calibración " + to_string(inicial) + " -> " + to_string(despues5) + " -> recaptura " + to_string(recaptura),
            ""};
}

Resultado T42(){
    const char *variable = getenv("OPENCV_OPENCL_DEVICE");
    bool procesoSinDispositivo = variable && string(variable) == "disabled";
    string dispositivo = describirOpenCL();
    bool hayOpenCL = ocl::useOpenCL();
    vector<Mat> fotos = secuenciaDemo(Size(640, 480), 20);
    ProcesadorAndroid cpu, conOpenCL;
    vector<int> par = cpu.parametros(), parOpenCL = par;
    parOpenCL[P_OPENCL] = 1;
    double peorMaxima = 0, peorMedia = 0, subida = 0, bajada = 0;
    int activos = 0;
    for(const Mat &f : fotos){
        Mat a = procesarComoAndroid(cpu, f, par), b = procesarComoAndroid(conOpenCL, f, parOpenCL);
        peorMaxima = std::max(peorMaxima, norm(a, b, NORM_INF));
        peorMedia = std::max(peorMedia, diferenciaMedia(a, b));
        activos += conOpenCL.tiempos.openCL;
        subida += conOpenCL.tiempos.subida;
        bajada += conOpenCL.tiempos.bajada;
    }
    string resumen = "OpenCL: " + dispositivo + "; fotogramas con OpenCL activo = " + to_string(activos) + " de 20; CPU vs " +
                     "ruta UMat: máxima " + num(peorMaxima, 0) + ", peor diferencia media " + num(peorMedia, 4);
    if(procesoSinDispositivo || !hayOpenCL){
        // Sin dispositivo: la ruta UMat ejecuta el código de la CPU (diferencia 0) y el procesador informa openCL = false.
        bool ok = activos == 0 && peorMaxima == 0 && dispositivo.rfind("no disponible", 0) == 0;
        return {ok ? 0 : 1,
                "sin dispositivo OpenCL, pedir OpenCL no falla: la ruta UMat da exactamente lo mismo que la CPU y "
                "tiempos.openCL = false en los 20 fotogramas",
                resumen, ""};
    }
    // Con dispositivo: OpenCL activo y salida equivalente (criterio de T28); después, el caso sin dispositivo en un
    // proceso aparte, porque OpenCV decide si hay dispositivo una sola vez por proceso.
    string yo = fs::read_symlink("/proc/self/exe").string();
    auto [codigo, texto] = ejecutar("OPENCV_OPENCL_DEVICE=disabled " + comillas(yo) + " " + comillas(rutaApp) + " T42");
    string hijo = lineaQueEmpieza(texto, "    Observado:");
    bool ok = activos == 20 && peorMedia <= 0.5 && subida > 0 && bajada > 0 && codigo == 0;
    return {ok ? 0 : 1,
            "con dispositivo: OpenCL activo en los 20 fotogramas, subida y bajada medidas y peor diferencia media con la CPU "
            "<= 0,5 niveles (criterio de T28); y en un proceso con OPENCV_OPENCL_DEVICE=disabled la ruta UMat da lo mismo "
            "que la CPU (diferencia 0) e informa openCL = false",
            resumen + "; subida " + num(subida / 20, 3) + " ms, bajada " + num(bajada / 20, 3) +
                " ms por fotograma | proceso sin dispositivo: código " + to_string(codigo) + ", " + hijo.substr(hijo.find(':') + 1),
            ""};
}

Resultado T43(){
    string dispositivo = describirOpenCL();
    bool hayOpenCL = ocl::useOpenCL();
    ProcesadorAndroid p;
    vector<int> par = p.parametros();
    int rechazadas = 0;
    for(const Mat &malo : {Mat(), Mat(480, 640, CV_8UC3, Scalar::all(0)), Mat(480, 640, CV_8UC1, Scalar(0))}){
        Mat s;
        try{
            p.procesar(malo, s);
        }catch(const cv::Exception &){
            rechazadas++;
        }
    }
    // Giro de pantalla: los fotogramas pasan de 640x480 a 480x640; el eco empieza de nuevo y la app sigue.
    vector<Mat> horizontal = secuenciaDemo(Size(640, 480), 12), vertical = secuenciaDemo(Size(480, 640), 3);
    for(const Mat &f : horizontal){
        procesarComoAndroid(p, f, par);
    }
    size_t antes = p.cpu.buffer.size();
    Mat girada = procesarComoAndroid(p, vertical[0], par);
    bool giroOk = antes == (size_t)p.cpu.capacidadBuffer() && p.cpu.buffer.size() == 1 && girada.size() == Size(480, 640);

    // Crear y liberar el procesador 30 veces (como abrir y cerrar la app), alternando CPU y OpenCL: la RAM no crece.
    auto ciclo = [&](bool usarOpenCL){
        ProcesadorAndroid q;
        vector<int> v = q.parametros();
        v[P_OPENCL] = usarOpenCL;
        for(int i = 0; i < 15; i++){
            procesarComoAndroid(q, horizontal[i % horizontal.size()], v);
        }
    };
    for(int i = 0; i < 4; i++){
        ciclo(hayOpenCL && i % 2);
    }
    double ram0 = memoriaRAMMB();
    for(int i = 0; i < 30; i++){
        ciclo(hayOpenCL && i % 2);
    }
    double ram1 = memoriaRAMMB();
    bool ok = rechazadas == 3 && giroOk && ram1 - ram0 <= 16;
    return {ok ? 0 : 1,
            "fotograma vacío, BGR o gris en lugar de RGBA: excepción controlada (3 de 3); al girar (640x480 -> 480x640) el "
            "eco empieza de nuevo y la salida es 480x640; 30 ciclos de crear, procesar 15 fotogramas y liberar (CPU y "
            "OpenCL alternados si hay dispositivo) hacen crecer la RAM <= 16 MB",
            "rechazadas " + to_string(rechazadas) + "; búfer " + to_string(antes) + " -> " + to_string(p.cpu.buffer.size()) +
                " al girar, salida " + to_string(girada.cols) + "x" + to_string(girada.rows) + "; RAM " + num(ram0, 1) +
                " -> " + num(ram1, 1) + " MB (" + (hayOpenCL ? "con" : "sin") + " OpenCL)",
            ""};
}

Resultado T44(){
    vector<Mat> fotos = secuenciaDemo(Size(640, 480), 10);
    string md = benchmarkAndroid(fotos, carpeta.string(), 5);
    bool hayOpenCL = ocl::useOpenCL();
    ifstream csv(archivo("benchmark_android.csv"));
    int filas = -1; // sin el encabezado
    for(string linea; getline(csv, linea);){
        filas++;
    }
    int esperadas = 3 * (hayOpenCL ? 2 : 1);
    bool imagenes = !hayOpenCL || (fs::exists(archivo("salida_cpu.png")) && fs::exists(archivo("salida_opencl.png")) &&
                                   fs::exists(archivo("diferencia_x50.png")));
    bool contenido = md.find("## Tiempos por fotograma") != string::npos && md.find("1280x720") != string::npos &&
                     md.find("ritmo de camara") != string::npos && md.find("## Perfil por etapa") != string::npos &&
                     (!hayOpenCL || md.find("## Diferencia entre la salida CPU y la OpenCL") != string::npos);
    bool ok = filas == esperadas && fs::file_size(archivo("benchmark_android.md")) > 0 && imagenes && contenido;
    return {ok ? 0 : 1,
            "el benchmark de la app (mismas funciones medirPipeline y compararPipelines del escritorio) escribe "
            "benchmark_android.md y .csv con 640x480, 1280x720 y ritmo de cámara para cada pipeline disponible, el perfil "
            "por etapa y, con OpenCL, la equivalencia y sus imágenes",
            "filas del CSV = " + to_string(filas) + " de " + to_string(esperadas) + "; secciones " +
                (contenido ? "completas" : "INCOMPLETAS") + "; imágenes " + (imagenes ? "sí" : "NO") + " (" +
                (hayOpenCL ? "con" : "sin") + " OpenCL)",
            "benchmark_android.md, benchmark_android.csv" + string(hayOpenCL ? ", salida_cpu.png, salida_opencl.png, "
                                                                              "diferencia_x50.png" : "")};
}

// ---------- Etapa 5: peso del kernel DoG (h' = g h) ----------

Resultado T45(){
    // a) El kernel: con g = 1 es idéntico al de antes y con g = 2 es exactamente el doble; la suma sigue en 0.
    Mat h = ParametrosEco::kernelDoG(11);
    double igual = norm(h, ParametrosEco::kernelDoG(11, 1.0), NORM_INF);
    double doble = norm(ParametrosEco::kernelDoG(11, 2.0), h * 2.0, NORM_INF);
    double suma = std::abs(sum(ParametrosEco::kernelDoG(11, 2.0))[0]);
    // b) En el boceto: con el valor por defecto (10) la respuesta es la de la fórmula anterior, filter2D con el kernel
    //    sin peso; con 20 es el doble (convolución lineal) y el trazo crece con el peso (umbral efectivo tau / g).
    Mat f = secuenciaDemo(Size(640, 480), 1)[0];
    EcoBoceto bajo, normal, alto;
    bajo.pesoDoG = 5;
    alto.pesoDoG = 20;
    bajo.bocetar(f);
    normal.bocetar(f);
    alto.bocetar(f);
    Mat referencia;
    filter2D(normal.suavizada, referencia, CV_32F, ParametrosEco::kernelDoG(normal.kernelPropio));
    double difReferencia = norm(normal.respuesta, referencia, NORM_INF);
    double difDoble = norm(alto.respuesta, normal.respuesta * 2.0, NORM_INF);
    int trazoBajo = countNonZero(bajo.trazos), trazoNormal = countNonZero(normal.trazos),
        trazoAlto = countNonZero(alto.trazos);
    double tintaBajo = sum(bajo.trazos)[0], tintaNormal = sum(normal.trazos)[0], tintaAlto = sum(alto.trazos)[0];
    // c) Normalización del parámetro que llega de la interfaz.
    ParametrosEco p;
    bool porDefecto = p.pesoDoG == 10;
    p.pesoDoG = 0;
    p.normalizarParametros();
    int minimo = p.pesoDoG;
    p.pesoDoG = 999;
    p.normalizarParametros();
    int maximo = p.pesoDoG;

    Mat papeles[3], lienzo;
    bitwise_not(bajo.trazos, papeles[0]);
    bitwise_not(normal.trazos, papeles[1]);
    bitwise_not(alto.trazos, papeles[2]);
    hconcat(papeles, 3, lienzo);
    imwrite(archivo("T45_trazo_peso_0.5_1.0_2.0.png"), lienzo);
    bool ok = igual == 0 && doble == 0 && suma < 1e-5 && difReferencia == 0 && difDoble <= 1e-3 &&
              trazoBajo <= trazoNormal && trazoNormal <= trazoAlto && tintaBajo < tintaNormal && tintaNormal < tintaAlto &&
              porDefecto && minimo == 1 && maximo == 50;
    return {ok ? 0 : 1,
            "kernelDoG(k, 1) idéntico al kernel anterior y kernelDoG(k, 2) = 2 h exacto, con suma 0; con el peso por "
            "defecto (10 = 1,0) la respuesta del boceto es la de filter2D con el kernel sin peso (diferencia 0) y con 20 "
            "es el doble; el trazo (píxeles y tinta) crece con el peso; el parámetro se normaliza a 1..50",
            "kernel: g = 1 dif. " + num(igual, 0) + ", g = 2 dif. " + num(doble, 0) + ", suma " + num(suma, 7) +
                "; respuesta: dif. con la anterior " + num(difReferencia, 0) + ", con 2x " + num(difDoble, 6) +
                "; píxeles de trazo con g = 0,5 / 1 / 2: " + to_string(trazoBajo) + " / " + to_string(trazoNormal) +
                " / " + to_string(trazoAlto) + "; tinta " + num(tintaBajo, 0) + " / " + num(tintaNormal, 0) + " / " +
                num(tintaAlto, 0) + "; por defecto " + (porDefecto ? "10" : "OTRO") + "; normalizado 0 -> " +
                to_string(minimo) + ", 999 -> " + to_string(maximo),
            "T45_trazo_peso_0.5_1.0_2.0.png"};
}

int main(int argc, char *argv[]){
    if(argc < 2){
        cerr << "Uso: ./pruebas.bin <ruta de vision.bin> [T01..T45]" << endl;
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
        {"T32", "Vista 3D: módulo viz disponible y render real fuera de pantalla (EGL)", T32},
        {"T33", "Vista 3D: la textura se ve completa y derecha (píxel -> textura -> pantalla)", T33},
        {"T34", "Vista 3D: cada fotograma llega a la textura, en orden, también al cambiar de objeto", T34},
        {"T35", "Vista 3D: la aplicación muestra la salida real de CPU y de OpenCL", T35},
        {"T36", "Vista 3D: 600 fotogramas del prisma girando sin crecer la memoria", T36},
        {"T37", "Vista 3D: poses de las caras y proyección pinhole iguales al render de VTK", T37},
        {"T38", "Vista 3D: crear y cerrar la vista 10 veces libera los recursos", T38},
        {"T39", "Vista 3D: vídeo de archivo sin webcam, exportado fuera de pantalla", T39},
        {"T40", "Android: RGBA de la cámara -> misma salida que EcoBoceto; vistas del tamaño del fotograma", T40},
        {"T41", "Android: parámetros de la interfaz, normalización, historial y modo siluetas", T41},
        {"T42", "Android: OpenCL si hay dispositivo; sin dispositivo, la ruta UMat cae a la CPU y lo informa", T42},
        {"T43", "Android: errores controlados, giro de pantalla y crear/liberar sin fugas", T43},
        {"T44", "Android: benchmark de la app con las funciones del escritorio", T44},
        {"T45", "Peso del kernel DoG: g = 1 reproduce el boceto anterior; respuesta lineal y trazo creciente", T45},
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
