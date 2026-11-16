// Principal.cpp — Práctica 2-1, Parte 1: aplicación de escritorio C++17 + OpenCV (HighGUI).
//   Modo textura: HSV -> inRange -> limpieza -> β float -> (1-β)·frame + β·textura.
//   Modo canales: (1-α)·B + α·R en escala de grises, α con trackbar; vistas B, G y R sueltas.
//   Modo bordes:  Ejemplo 8 del docente (lienzo 4x2 con Gauss, Laplaciano, Sobel y Canny) corregido.
// Fuente: webcam (por defecto) o archivo de vídeo (--video) para pruebas reproducibles.
// --sin-ventanas procesa un vídeo sin HighGUI y guarda vídeo + capturas (evidencias reproducibles del informe).
#include "Procesamiento.hpp"
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/videoio.hpp>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
namespace fs = std::filesystem;

#ifndef RECURSOS_DIR
#define RECURSOS_DIR "recursos"
#endif

enum Codigo { OK = 0, ERR_ARGUMENTOS = 1, ERR_TEXTURA = 2, ERR_FUENTE = 3, ERR_SIN_FRAMES = 4 }; // códigos de salida
enum class Modo { Textura, Canales, Bordes };
static string nombreModo(Modo m){ return m == Modo::Textura ? "textura" : m == Modo::Canales ? "canales" : "bordes"; }

struct Parametros {
    RangoHSV rango;
    int limpieza = 7;      // lado del elemento estructurante de la limpieza de la máscara
    int suavizado = 5;     // radio del gaussiano aplicado a β (0 = borde duro)
    double opacidad = 1.0; // escala de β
    double alfa = 0.5;     // peso del canal rojo en (1-α)·B + α·R
    int vista = 0;         // 0 = mezcla, 1 = solo B, 2 = solo G, 3 = solo R
    int razonPct = 130;    // Canny: alto = bajo·130/100, como el valor inicial del docente
    int kernelMorf = 3;    // lado del elemento de la erosión (Ejemplo 8)
};
static const double UMBRAL_BAJO = 50.0; // Canny: mismo umbral bajo que el docente

struct Opciones {
    int camara = 0, maxFrames = 0; // maxFrames = 0: todos
    string video, textura = string(RECURSOS_DIR) + "/textura.jpg", salida = "salida_prueba";
    Modo modo = Modo::Textura;
    bool sinVentanas = false;
    Parametros p;
};

static void uso(){
    cerr << "Uso: vision.bin [--camara N | --video ruta] [--textura ruta] [--modo textura|canales|bordes]\n"
            "                [--hsv hmin,smin,vmin,hmax,smax,vmax] [--alfa 0..1] [--suavizado r] [--limpieza k]\n"
            "                [--sin-ventanas --salida carpeta [--max-frames N]]\n";
}

static bool leerOpciones(int argc, char **argv, Opciones &o){
    try {
        for(int i = 1; i < argc; i++){
            const string a = argv[i];
            auto valor = [&]() -> string {
                if(i + 1 >= argc) throw invalid_argument("falta el valor de " + a);
                return argv[++i];
            };
            if(a == "--camara") o.camara = stoi(valor());
            else if(a == "--video") o.video = valor();
            else if(a == "--textura") o.textura = valor();
            else if(a == "--salida") o.salida = valor();
            else if(a == "--max-frames") o.maxFrames = stoi(valor());
            else if(a == "--sin-ventanas") o.sinVentanas = true;
            else if(a == "--alfa") o.p.alfa = stod(valor());
            else if(a == "--suavizado") o.p.suavizado = stoi(valor());
            else if(a == "--limpieza") o.p.limpieza = stoi(valor());
            else if(a == "--modo"){
                const string m = valor();
                if(m == "textura") o.modo = Modo::Textura;
                else if(m == "canales") o.modo = Modo::Canales;
                else if(m == "bordes") o.modo = Modo::Bordes;
                else throw invalid_argument("modo desconocido: " + m);
            }
            else if(a == "--hsv"){
                RangoHSV &r = o.p.rango;
                char c1, c2, c3, c4, c5;
                istringstream ss(valor());
                if(!(ss >> r.hMin >> c1 >> r.sMin >> c2 >> r.vMin >> c3 >> r.hMax >> c4 >> r.sMax >> c5 >> r.vMax))
                    throw invalid_argument("--hsv espera seis enteros separados por comas");
            }
            else throw invalid_argument("opción desconocida: " + a);
        }
        if(!(o.p.alfa >= 0.0 && o.p.alfa <= 1.0)) throw invalid_argument("--alfa debe estar en [0,1]"); // rechaza NaN
        if(o.p.suavizado < 0 || o.p.suavizado > 30) throw invalid_argument("--suavizado debe estar en [0,30]");
        if(o.p.limpieza < 0 || o.p.limpieza > 31) throw invalid_argument("--limpieza debe estar en [0,31]");
        if(o.maxFrames < 0) throw invalid_argument("--max-frames no puede ser negativo");
        if(o.sinVentanas && o.video.empty()) throw invalid_argument("--sin-ventanas requiere --video");
    } catch(const exception &e){
        cerr << "Error en los argumentos: " << e.what() << endl;
        uso();
        return false;
    }
    return true;
}

// Estado que se reutiliza entre fotogramas.
struct Estado {
    Mat textura, texturaRedim; // leída del disco y redimensionada al frame (solo se recalcula si cambia el tamaño)
    Mat mascara;               // última máscara binaria (para las capturas)
};

// Procesa un fotograma según el modo. "auxiliar" recibe β (textura), el canal R (canales) o la erosión (bordes).
static Mat procesar(const Mat &frame, Modo modo, const Parametros &p, Estado &e, Mat &auxiliar){
    if(modo == Modo::Textura){
        if(e.texturaRedim.size() != frame.size()) resize(e.textura, e.texturaRedim, frame.size(), 0, 0, INTER_AREA);
        e.mascara = segmentarHSV(frame, p.rango, p.limpieza);
        const Mat beta = mascaraBeta(e.mascara, p.suavizado, p.opacidad);
        beta.convertTo(auxiliar, CV_8UC3, 255.0);
        return fusionarTextura(frame, e.texturaRedim, beta);
    }
    if(modo == Modo::Canales){
        extractChannel(frame, auxiliar, 2);                              // canal rojo (R) como referencia auxiliar
        if(p.vista == 2){ Mat g; extractChannel(frame, g, 1); return g; } // solo G
        return mezclarCanales(frame, p.vista == 1 ? 0.0 : p.vista == 3 ? 1.0 : p.alfa); // 1 solo B, 3 solo R
    }
    Mat pequeno, lienzo; // bordes: mismo reescalado 0.7 que el docente
    resize(frame, pequeno, Size(), 0.7, 0.7);
    const int lado = ladoKernel(p.kernelMorf);
    const Mat elemento = getStructuringElement(MORPH_CROSS, Size(lado, lado));
    lienzoBordes(pequeno, UMBRAL_BAJO, p.razonPct, elemento, lienzo, auxiliar);
    return lienzo;
}

static Mat aBGR(const Mat &m){
    if(m.channels() == 3) return m;
    Mat bgr; cvtColor(m, bgr, COLOR_GRAY2BGR); return bgr;
}

// ---------- Modo sin ventanas: pruebas reproducibles con un archivo de vídeo ----------
static int ejecutarSinVentanas(VideoCapture &fuente, const Opciones &o, Estado &e){
    fs::create_directories(o.salida);
    const string base = o.salida + "/" + nombreModo(o.modo);
    const double fps = fuente.get(CAP_PROP_FPS) > 0 ? fuente.get(CAP_PROP_FPS) : 30.0;
    const int total = (int)fuente.get(CAP_PROP_FRAME_COUNT);
    const int capturaEn = max(0, (o.maxFrames > 0 ? min(o.maxFrames, total) : total) / 2); // fotograma central

    VideoWriter grabador;
    Mat frame, auxiliar;
    TickMeter reloj;
    int n = 0;
    for(; (o.maxFrames == 0 || n < o.maxFrames) && fuente.read(frame); n++){
        reloj.start();
        const Mat salida = procesar(frame, o.modo, o.p, e, auxiliar);
        reloj.stop();
        const Mat bgr = aBGR(salida);
        if(n == 0 && !grabador.open(base + ".avi", VideoWriter::fourcc('M','J','P','G'), fps, bgr.size()))
            cerr << "Aviso: no se pudo abrir el VideoWriter; solo se guardan capturas." << endl;
        if(grabador.isOpened()) grabador.write(bgr);
        if(n != capturaEn) continue;

        imwrite(base + "_frame.png", frame); // capturas del fotograma central para el informe
        imwrite(base + "_resultado.png", salida);
        if(o.modo == Modo::Textura){
            imwrite(base + "_mascara_binaria.png", e.mascara);
            imwrite(base + "_beta.png", auxiliar);
            const Mat betaDura = mascaraBeta(e.mascara, 0, o.p.opacidad); // misma escena con borde duro
            imwrite(base + "_resultado_borde_duro.png", fusionarTextura(frame, e.texturaRedim, betaDura));
        } else if(o.modo == Modo::Canales){
            for(int a : {0, 25, 50, 75, 100}){
                ostringstream ruta; ruta << base << "_alfa_" << setw(3) << setfill('0') << a << ".png";
                imwrite(ruta.str(), mezclarCanales(frame, a / 100.0));
            }
            Mat g; extractChannel(frame, g, 1); imwrite(base + "_solo_G.png", g);
        } else imwrite(base + "_morfologia.png", auxiliar);
    }
    grabador.release();
    if(n == 0){ cerr << "Error: el vídeo no contiene fotogramas válidos." << endl; return ERR_SIN_FRAMES; }
    cout << "modo=" << nombreModo(o.modo) << " fotogramas=" << n << " ms_por_fotograma=" << fixed << setprecision(3)
         << reloj.getAvgTimeMilli() << " salida=" << base << ".avi" << endl;
    return OK;
}

// ---------- Modo interactivo (HighGUI) ----------
static const string VENTANA = "Practica 2-1 - Salida", CONTROLES = "Controles", AUXILIAR = "Mascara beta / Morfologia";
static const string VISTA = "Vista 0M 1B 2G 3R";

// Única tabla de trackbars: se crean sin puntero y se leen con getTrackbarPos en cada fotograma, como en los ejemplos
// del docente; cada control es independiente (sin callbacks compartidos). Los parámetros reales en [0,1] van en %.
struct Control { string nombre; int maximo; int *entero; double *real = nullptr; };
static vector<Control> controles(Parametros &p){
    return {{"H min", 180, &p.rango.hMin}, {"S min", 255, &p.rango.sMin}, {"V min", 255, &p.rango.vMin},
            {"H max", 180, &p.rango.hMax}, {"S max", 255, &p.rango.sMax}, {"V max", 255, &p.rango.vMax},
            {"Limpieza", 31, &p.limpieza}, {"Suavizado beta", 30, &p.suavizado},
            {"Opacidad %", 100, nullptr, &p.opacidad}, {"Alfa %", 100, nullptr, &p.alfa},
            {VISTA, 3, &p.vista}, {"Canny razon %", 400, &p.razonPct}, {"Kernel morf", 37, &p.kernelMorf}};
}

static void crearControles(Parametros &p){
    namedWindow(CONTROLES, WINDOW_NORMAL);
    Mat panel(230, 520, CV_8UC3, Scalar(40, 40, 40));
    const char *ayuda[] = {"t/1 textura | c/2 canales | b/3 bordes (ejemplo docente)",
                           "Canales: m mezcla | v solo G | r solo R | Vista=1 solo B",
                           "g = iniciar/detener grabacion (carpeta grabaciones/)",
                           "s o p = captura PNG | ESC o q = salir",
                           "Textura: ajustar H/S/V hasta que la mascara cubra la prenda",
                           "Alfa %: 0 -> canal B, 100 -> canal R"};
    for(int i = 0; i < 6; i++)
        putText(panel, ayuda[i], Point(10, 30 + 33 * i), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(230, 230, 230), 1, LINE_AA);
    imshow(CONTROLES, panel);
    for(const Control &c : controles(p)){
        createTrackbar(c.nombre, CONTROLES, nullptr, c.maximo);
        setTrackbarPos(c.nombre, CONTROLES, c.entero ? *c.entero : (int)lround(*c.real * 100));
    }
    setTrackbarMin("Canny razon %", CONTROLES, 100); // umbral alto >= bajo
}

static void leerControles(Parametros &p){
    for(const Control &c : controles(p)){
        const int posicion = getTrackbarPos(c.nombre, CONTROLES);
        if(c.entero) *c.entero = posicion;
        else *c.real = posicion / 100.0;
    }
}

static string marcaTiempo(){
    const time_t t = time(nullptr);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y%m%d_%H%M%S", localtime(&t));
    return buf;
}

static int ejecutarInteractivo(VideoCapture &fuente, Opciones &o, Estado &e, bool esCamara){
    // Con Qt bajo Wayland las ventanas se veían de 1x1 (medido en el proyecto interciclo); XWayland las muestra bien.
    setenv("QT_QPA_PLATFORM", "xcb;wayland", 0);
    namedWindow(VENTANA, WINDOW_AUTOSIZE);
    namedWindow(AUXILIAR, WINDOW_AUTOSIZE);
    Parametros &p = o.p;
    crearControles(p);

    const double fps = fuente.get(CAP_PROP_FPS) > 0 ? fuente.get(CAP_PROP_FPS) : 30.0;
    fs::create_directories("grabaciones");
    VideoWriter grabador;
    Size tamGrabacion;
    bool grabando = false;
    Mat frame, auxiliar;
    TickMeter reloj, bucle;
    for(int n = 0; o.maxFrames == 0 || n < o.maxFrames; n++){
        bucle.start();
        if(!fuente.read(frame)){ // cámara desconectada o fin del vídeo: no se procesa un frame vacío
            if(n == 0){ cerr << "Error: la fuente no entregó ningún fotograma." << endl; return ERR_SIN_FRAMES; }
            cout << "Fin de la fuente de vídeo." << endl;
            break;
        }
        if(esCamara) flip(frame, frame, 1); // espejo, como en el Ejemplo 3 del docente
        leerControles(p);
        reloj.start();
        Mat vista = aBGR(procesar(frame, o.modo, p, e, auxiliar)); // matriz nueva en cada fotograma: se puede rotular
        reloj.stop();

        ostringstream info;
        info << nombreModo(o.modo) << " | proc " << fixed << setprecision(1) << reloj.getAvgTimeMilli()
             << " ms | " << (bucle.getCounter() ? bucle.getFPS() : 0.0) << " FPS" << (grabando ? " | REC" : "");
        putText(vista, info.str(), Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2, LINE_AA);
        imshow(VENTANA, vista);
        if(!auxiliar.empty()) imshow(AUXILIAR, auxiliar);

        if(grabando && (!grabador.isOpened() || vista.size() != tamGrabacion)){ // archivo nuevo si cambia el tamaño
            const string ruta = "grabaciones/demo_" + nombreModo(o.modo) + "_" + marcaTiempo() + ".avi";
            tamGrabacion = vista.size();
            if(grabador.open(ruta, VideoWriter::fourcc('M','J','P','G'), fps, tamGrabacion))
                cout << "Grabando en " << ruta << endl;
            else { cerr << "No se pudo abrir el VideoWriter." << endl; grabando = false; }
        }
        if(grabando) grabador.write(vista);

        const int tecla = tolower(waitKey(1) & 0xFF);
        bucle.stop();
        if(tecla == 27 || tecla == 'q') break;
        else if(tecla == '1' || tecla == 't') o.modo = Modo::Textura;
        else if(tecla == '2' || tecla == 'c') o.modo = Modo::Canales;
        else if(tecla == '3' || tecla == 'b') o.modo = Modo::Bordes;
        else if(tecla == 'm') setTrackbarPos(VISTA, CONTROLES, 0);
        else if(tecla == 'v') setTrackbarPos(VISTA, CONTROLES, 2);
        else if(tecla == 'r') setTrackbarPos(VISTA, CONTROLES, 3);
        else if(tecla == 'g'){
            grabando = !grabando;
            if(!grabando){ grabador.release(); cout << "Grabación detenida." << endl; }
        }
        else if(tecla == 's' || tecla == 'p'){
            const string ruta = "grabaciones/captura_" + nombreModo(o.modo) + "_" + marcaTiempo() + ".png";
            imwrite(ruta, vista);
            cout << "Captura: " << ruta << endl;
        }
    }
    grabador.release();
    fuente.release();
    destroyAllWindows();
    return OK;
}

int main(int argc, char *argv[]){
    Opciones o;
    if(!leerOpciones(argc, argv, o)) return ERR_ARGUMENTOS;

    Estado e;
    if(o.modo == Modo::Textura || !o.sinVentanas){ // en modo interactivo se puede pasar a textura en cualquier momento
        e.textura = imread(o.textura, IMREAD_COLOR);
        if(e.textura.empty()){
            cerr << "Error: no se pudo leer la textura '" << o.textura << "'. Indique otra con --textura ruta." << endl;
            return ERR_TEXTURA;
        }
    }

    const bool esCamara = o.video.empty();
    VideoCapture fuente = esCamara ? VideoCapture(o.camara) : VideoCapture(o.video);
    if(!fuente.isOpened()){
        if(esCamara)
            cerr << "Error: no se pudo abrir la cámara " << o.camara << ". Pruebe --camara N o --video archivo."
                 << endl;
        else cerr << "Error: no se pudo abrir el vídeo '" << o.video << "'." << endl;
        return ERR_FUENTE;
    }

    try {
        return o.sinVentanas ? ejecutarSinVentanas(fuente, o, e) : ejecutarInteractivo(fuente, o, e, esCamara);
    } catch(const exception &ex){ // parámetros inválidos detectados por Procesamiento.cpp
        cerr << "Error de procesamiento: " << ex.what() << endl;
        return ERR_ARGUMENTOS;
    }
}
