// Principal.cpp
// Práctica 2-1, Parte 1: aplicación de escritorio C++17 + OpenCV (HighGUI).
//   Modo 1 (textura): HSV -> inRange -> limpieza -> β float -> (1-β)·frame + β·textura.
//   Modo 2 (canales): (1-α)·B + α·R en escala de grises, α con trackbar; vistas B, G y R sueltas.
//   Modo 3 (bordes):  Ejemplo 8 del docente (lienzo 4x2 con Gauss, Laplaciano, Sobel y Canny) corregido.
// Fuente: webcam (por defecto) o archivo de vídeo (--video) para pruebas reproducibles.
// --sin-ventanas procesa un vídeo sin HighGUI y guarda vídeo + capturas (lo usan las pruebas automáticas).
#include "Procesamiento.hpp"

#include <opencv2/highgui/highgui.hpp>     // ventanas, trackbars, waitKey
#include <opencv2/imgcodecs/imgcodecs.hpp> // imread, imwrite
#include <opencv2/videoio/videoio.hpp>     // VideoCapture, VideoWriter

#include <cstdlib>    // setenv
#include <ctime>      // nombre de archivo con fecha
#include <filesystem> // crear carpetas de salida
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

// Códigos de salida (las pruebas los comprueban).
enum Codigo { OK = 0, ERR_ARGUMENTOS = 1, ERR_TEXTURA = 2, ERR_FUENTE = 3, ERR_SIN_FRAMES = 4 };
enum class Modo { Textura = 1, Canales = 2, Bordes = 3 };

struct Parametros {
    RangoHSV rango;
    int limpieza = 7;        // lado del elemento estructurante de la limpieza de la máscara
    int suavizado = 5;       // radio del gaussiano aplicado a β (0 = borde duro)
    double opacidad = 1.0;   // escala de β
    double alfa = 0.5;       // peso del canal rojo en (1-α)·B + α·R
    int vista = 0;           // 0 = mezcla, 1 = solo B, 2 = solo G, 3 = solo R
    double umbralBajo = 50.0;// Canny: mismo umbral bajo que el docente
    int razonPct = 130;      // Canny: alto = bajo·130/100, como el valor inicial del docente
    int kernelMorf = 3;      // lado del elemento de la erosión (Ejemplo 8)
};

struct Opciones {
    int camara = 0;
    string video, textura = string(RECURSOS_DIR) + "/textura.jpg", salida = "salida_prueba";
    Modo modo = Modo::Textura;
    bool sinVentanas = false;
    int maxFrames = 0; // 0 = todos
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
            string a = argv[i];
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
                string m = valor();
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
        if(!(o.p.alfa >= 0.0 && o.p.alfa <= 1.0)) throw invalid_argument("--alfa debe estar en [0,1]");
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

// Estado que se reutiliza entre fotogramas para no repetir trabajo.
struct Estado {
    Mat textura;        // textura tal como se leyó del disco
    Mat texturaRedim;   // textura al tamaño del frame (se recalcula solo si cambia el tamaño)
    Mat elemento;       // elemento estructurante del modo bordes
    int ladoElemento = -1;
    Mat mascara, beta;  // última máscara binaria y β (para la ventana de depuración y las capturas)
};

// Procesa un fotograma según el modo. "auxiliar" recibe β (textura) o la erosión (bordes) para mostrarla.
static Mat procesar(const Mat &frame, Modo modo, const Parametros &p, Estado &e, Mat &auxiliar){
    if(modo == Modo::Textura){
        if(e.texturaRedim.size() != frame.size())
            resize(e.textura, e.texturaRedim, frame.size(), 0, 0, INTER_AREA);
        e.mascara = segmentarHSV(frame, p.rango, p.limpieza);
        e.beta = mascaraBeta(e.mascara, p.suavizado, p.opacidad);
        e.beta.convertTo(auxiliar, CV_8UC3, 255.0);
        return fusionarTextura(frame, e.texturaRedim, e.beta);
    }
    if(modo == Modo::Canales){
        extractChannel(frame, auxiliar, 2); // Canal Rojo (R) como referencia auxiliar
        if(p.vista == 1) return mezclarCanales(frame, 0.0);   // solo B
        if(p.vista == 3) return mezclarCanales(frame, 1.0);   // solo R
        if(p.vista == 2){ Mat g; extractChannel(frame, g, 1); return g; } // solo G
        return mezclarCanales(frame, p.alfa);
    }
    // Bordes: mismo reescalado 0.7 que el docente; el elemento solo se recrea si cambia su tamaño.
    const int lado = ladoKernel(p.kernelMorf);
    if(lado != e.ladoElemento){
        e.elemento = getStructuringElement(MORPH_CROSS, Size(lado, lado));
        e.ladoElemento = lado;
    }
    Mat pequeno, lienzo;
    resize(frame, pequeno, Size(), 0.7, 0.7);
    lienzoBordes(pequeno, p.umbralBajo, p.razonPct, e.elemento, lienzo, auxiliar);
    return lienzo;
}

static string nombreModo(Modo m){
    return m == Modo::Textura ? "textura" : (m == Modo::Canales ? "canales" : "bordes");
}

static Mat aBGR(const Mat &m){
    if(m.channels() == 3) return m;
    Mat bgr; cvtColor(m, bgr, COLOR_GRAY2BGR); return bgr;
}

// ---------- Modo sin ventanas: pruebas reproducibles con un archivo de vídeo ----------
static int ejecutarSinVentanas(VideoCapture &fuente, const Opciones &o, Estado &e){
    fs::create_directories(o.salida);
    const string base = o.salida + "/" + nombreModo(o.modo);
    double fps = fuente.get(CAP_PROP_FPS);
    if(!(fps > 0)) fps = 30.0;
    const int total = (int)fuente.get(CAP_PROP_FRAME_COUNT);
    const int capturaEn = max(0, (o.maxFrames > 0 ? min(o.maxFrames, total) : total) / 2);

    VideoWriter grabador;
    Mat frame, salida, auxiliar;
    TickMeter reloj;
    int procesados = 0;
    while(o.maxFrames == 0 || procesados < o.maxFrames){
        fuente >> frame;
        if(frame.empty()) break; // fin del vídeo
        reloj.start();
        salida = procesar(frame, o.modo, o.p, e, auxiliar);
        reloj.stop();
        Mat bgr = aBGR(salida);
        if(!grabador.isOpened()){
            grabador.open(base + ".avi", VideoWriter::fourcc('M','J','P','G'), fps, bgr.size());
            if(!grabador.isOpened()) cerr << "Aviso: no se pudo abrir el VideoWriter; solo se guardan capturas." << endl;
        }
        if(grabador.isOpened()) grabador.write(bgr);

        if(procesados == capturaEn){ // capturas del fotograma central para el informe
            imwrite(base + "_frame.png", frame);
            imwrite(base + "_resultado.png", salida);
            if(o.modo == Modo::Textura){
                imwrite(base + "_mascara_binaria.png", e.mascara);
                imwrite(base + "_beta.png", auxiliar);
                Parametros duro = o.p; duro.suavizado = 0; // misma escena con borde duro, para comparar
                Mat betaDura = mascaraBeta(e.mascara, 0, duro.opacidad);
                imwrite(base + "_resultado_borde_duro.png", fusionarTextura(frame, e.texturaRedim, betaDura));
            } else if(o.modo == Modo::Canales){
                for(int a : {0, 25, 50, 75, 100}){
                    ostringstream n; n << base << "_alfa_" << setw(3) << setfill('0') << a << ".png";
                    imwrite(n.str(), mezclarCanales(frame, a / 100.0));
                }
                Mat g; extractChannel(frame, g, 1); imwrite(base + "_solo_G.png", g);
            } else {
                imwrite(base + "_morfologia.png", auxiliar);
            }
        }
        procesados++;
    }
    grabador.release();
    if(procesados == 0){ cerr << "Error: el vídeo no contiene fotogramas válidos." << endl; return ERR_SIN_FRAMES; }
    cout << "modo=" << nombreModo(o.modo) << " fotogramas=" << procesados
         << " ms_por_fotograma=" << fixed << setprecision(3) << reloj.getAvgTimeMilli()
         << " salida=" << base << ".avi" << endl;
    return OK;
}

// ---------- Modo interactivo (HighGUI) ----------
static const string VENTANA = "Practica 2-1 - Salida";
static const string CONTROLES = "Controles";
static const string AUXILIAR = "Mascara beta / Morfologia";

static void eventoKernel(int v, void *dato){ // callback exclusivo del kernel morfológico
    static_cast<Parametros *>(dato)->kernelMorf = v;
}

static void crearControles(Parametros &p){
    namedWindow(CONTROLES, WINDOW_NORMAL);
    Mat panel(230, 520, CV_8UC3, Scalar(40, 40, 40));
    const vector<string> lineas = {
        "1 textura | 2 canales | 3 bordes (ejemplo docente)",
        "Canales: b = solo B, v = solo G, r = solo R, m = mezcla",
        "g = iniciar/detener grabacion (carpeta grabaciones/)",
        "c = captura PNG | ESC o q = salir",
        "Textura: ajustar H/S/V hasta que la mascara cubra la prenda",
        "Alfa %: 0 -> canal B, 100 -> canal R"};
    for(size_t i = 0; i < lineas.size(); i++)
        putText(panel, lineas[i], Point(10, 30 + 33 * (int)i), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(230, 230, 230), 1, LINE_AA);
    imshow(CONTROLES, panel);
    // Trackbars sin puntero (se leen con getTrackbarPos en cada fotograma, como en los ejemplos del docente).
    createTrackbar("H min", CONTROLES, nullptr, 180); setTrackbarPos("H min", CONTROLES, p.rango.hMin);
    createTrackbar("S min", CONTROLES, nullptr, 255); setTrackbarPos("S min", CONTROLES, p.rango.sMin);
    createTrackbar("V min", CONTROLES, nullptr, 255); setTrackbarPos("V min", CONTROLES, p.rango.vMin);
    createTrackbar("H max", CONTROLES, nullptr, 180); setTrackbarPos("H max", CONTROLES, p.rango.hMax);
    createTrackbar("S max", CONTROLES, nullptr, 255); setTrackbarPos("S max", CONTROLES, p.rango.sMax);
    createTrackbar("V max", CONTROLES, nullptr, 255); setTrackbarPos("V max", CONTROLES, p.rango.vMax);
    createTrackbar("Limpieza", CONTROLES, nullptr, 31); setTrackbarPos("Limpieza", CONTROLES, p.limpieza);
    createTrackbar("Suavizado beta", CONTROLES, nullptr, 30); setTrackbarPos("Suavizado beta", CONTROLES, p.suavizado);
    createTrackbar("Opacidad %", CONTROLES, nullptr, 100); setTrackbarPos("Opacidad %", CONTROLES, (int)lround(p.opacidad * 100));
    createTrackbar("Alfa %", CONTROLES, nullptr, 100); setTrackbarPos("Alfa %", CONTROLES, (int)lround(p.alfa * 100));
    createTrackbar("Vista 0M 1B 2G 3R", CONTROLES, nullptr, 3); setTrackbarPos("Vista 0M 1B 2G 3R", CONTROLES, p.vista);
    createTrackbar("Canny razon %", CONTROLES, nullptr, 400); setTrackbarMin("Canny razon %", CONTROLES, 100);
    setTrackbarPos("Canny razon %", CONTROLES, p.razonPct);
    createTrackbar("Kernel morf", CONTROLES, nullptr, 37, eventoKernel, &p); setTrackbarPos("Kernel morf", CONTROLES, p.kernelMorf);
}

static void leerControles(Parametros &p){
    p.rango = {getTrackbarPos("H min", CONTROLES), getTrackbarPos("S min", CONTROLES), getTrackbarPos("V min", CONTROLES),
               getTrackbarPos("H max", CONTROLES), getTrackbarPos("S max", CONTROLES), getTrackbarPos("V max", CONTROLES)};
    p.limpieza = getTrackbarPos("Limpieza", CONTROLES);
    p.suavizado = getTrackbarPos("Suavizado beta", CONTROLES);
    p.opacidad = getTrackbarPos("Opacidad %", CONTROLES) / 100.0;
    p.alfa = getTrackbarPos("Alfa %", CONTROLES) / 100.0;
    p.vista = getTrackbarPos("Vista 0M 1B 2G 3R", CONTROLES);
    p.razonPct = getTrackbarPos("Canny razon %", CONTROLES);
    // kernelMorf lo actualiza su propio callback (eventoKernel).
}

static string marcaTiempo(){
    time_t t = time(nullptr);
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

    double fpsFuente = fuente.get(CAP_PROP_FPS);
    if(!(fpsFuente > 0)) fpsFuente = 30.0;
    fs::create_directories("grabaciones");
    VideoWriter grabador;
    Size tamGrabacion;
    bool grabando = false;
    Mat frame, salida, auxiliar;
    TickMeter reloj, bucle;
    int validos = 0;

    while(true){
        bucle.start();
        fuente >> frame;
        if(frame.empty()){ // cámara desconectada o fin del vídeo: no se procesa un frame vacío
            if(validos == 0){ cerr << "Error: la fuente no entregó ningún fotograma." << endl; return ERR_SIN_FRAMES; }
            cout << "Fin de la fuente de vídeo." << endl;
            break;
        }
        validos++;
        if(o.maxFrames > 0 && validos >= o.maxFrames) break;
        if(esCamara) flip(frame, frame, 1); // espejo, como en el Ejemplo 3 del docente
        leerControles(p);
        reloj.start();
        salida = procesar(frame, o.modo, p, e, auxiliar);
        reloj.stop();

        Mat vista = aBGR(salida).clone();
        ostringstream info;
        info << nombreModo(o.modo) << " | proc " << fixed << setprecision(1) << reloj.getAvgTimeMilli()
             << " ms | " << (bucle.getCounter() ? bucle.getFPS() : 0.0) << " FPS" << (grabando ? " | REC" : "");
        putText(vista, info.str(), Point(10, 25), FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 255, 255), 2, LINE_AA);
        imshow(VENTANA, vista);
        if(!auxiliar.empty()) imshow(AUXILIAR, auxiliar);

        if(grabando){
            if(!grabador.isOpened() || vista.size() != tamGrabacion){ // nuevo archivo si cambia el tamaño (cambio de modo)
                grabador.release();
                const string ruta = "grabaciones/demo_" + nombreModo(o.modo) + "_" + marcaTiempo() + ".avi";
                grabador.open(ruta, VideoWriter::fourcc('M','J','P','G'), fpsFuente, vista.size());
                tamGrabacion = vista.size();
                if(grabador.isOpened()) cout << "Grabando en " << ruta << endl;
                else { cerr << "No se pudo abrir el VideoWriter." << endl; grabando = false; }
            }
            if(grabador.isOpened()) grabador.write(vista);
        }

        const int tecla = waitKey(1) & 0xFF;
        bucle.stop();
        if(tecla == 27 || tecla == 'q') break;
        else if(tecla == '1' || tecla == 't' || tecla == 'T') o.modo = Modo::Textura;
        else if(tecla == '2' || tecla == 'c' || tecla == 'C') o.modo = Modo::Canales;
        else if(tecla == '3' || tecla == 'b' || tecla == 'B') o.modo = Modo::Bordes;
        else if(tecla == 'm') setTrackbarPos("Vista 0M 1B 2G 3R", CONTROLES, 0);
        else if(tecla == 'v') setTrackbarPos("Vista 0M 1B 2G 3R", CONTROLES, 2);
        else if(tecla == 'r') setTrackbarPos("Vista 0M 1B 2G 3R", CONTROLES, 3);
        else if(tecla == 'g' || tecla == 'G'){ grabando = !grabando; if(!grabando){ grabador.release(); cout << "Grabación detenida." << endl; } }
        else if(tecla == 's' || tecla == 'S' || tecla == 'p' || tecla == 'P'){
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
    if(o.modo == Modo::Textura || !o.sinVentanas){ // en modo interactivo se puede cambiar a textura en cualquier momento
        e.textura = imread(o.textura, IMREAD_COLOR);
        if(e.textura.empty()){
            cerr << "Error: no se pudo leer la textura '" << o.textura << "'. Indique otra con --textura ruta." << endl;
            return ERR_TEXTURA;
        }
    }

    const bool esCamara = o.video.empty();
    VideoCapture fuente = esCamara ? VideoCapture(o.camara) : VideoCapture(o.video);
    if(!fuente.isOpened()){
        if(esCamara) cerr << "Error: no se pudo abrir la cámara " << o.camara << ". Pruebe --camara N o --video archivo." << endl;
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
