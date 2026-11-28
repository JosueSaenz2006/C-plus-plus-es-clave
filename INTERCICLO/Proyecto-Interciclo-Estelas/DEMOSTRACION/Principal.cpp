// Principal.cpp - COPIA PARA DEMOSTRACIONES (grabar con OBS en una pantalla de 1920x1080)
// Es ../Principal.cpp con un solo cambio: cómo se muestran las ventanas del modo 2D (--2d). Pasan de WINDOW_AUTOSIZE
// a WINDOW_NORMAL y se colocan solas: Controles a la izquierda, Depuracion arriba a la derecha y Composicion abajo.
// Las imágenes no cambian de resolución: solo el tamaño con que se ven. El procesamiento es el mismo.
//
// Proyecto integrador, Parte I - Visión por Computador (UPS, Cuenca)
// Estelas temporales en vídeo, con dos modos:
//   eco       (principal)    eco temporal de fotogramas completos, con o sin boceto (EcoBoceto.cpp)
//   siluetas  (experimental) siluetas segmentadas con un fondo de referencia, versión del interciclo (Utilidades.cpp)
//
// Uso:
//   ./vision.bin                                    webcam 0
//   ./vision.bin 1                                  webcam 1
//   ./vision.bin video.mp4                          archivo de vídeo
//   ./vision.bin video.mp4 --salida estelas.avi     además exporta la composición
//   ./vision.bin video.mp4 --sin-ventanas --salida estelas.avi   sin interfaz gráfica
//   ./vision.bin --modo siluetas                    modo experimental
//   ./vision.bin video.mp4 --opencl                 modo eco con el pipeline OpenCL (cv::UMat) desde el inicio
//   ./vision.bin video.mp4 --benchmark carpeta      benchmark CPU vs OpenCL reproducible (Rendimiento.cpp)
//   Modo eco con ventanas: la salida se ve como textura de un plano o un prisma en una ventana VTK (Vista3D.cpp);
//   --2d vuelve a la ventana clásica. --sin-ventanas --salida-3d vista.avi dibuja la vista 3D fuera de pantalla.
//
// Teclas: ESC/q salir | p/espacio pausar | g guardar imagen PNG | r preset de referencia (eco)
//         b comparar CPU y OpenCL (eco) | f recapturar fondo (siluetas)
//         En la ventana 3D: ratón para girar (izq.), desplazar (centro) y acercar (rueda); espacio, b, g y ESC como
//         arriba; las demás teclas son de VTK (r recentra la cámara, j guarda una captura, q cierra).

#include "Utilidades.hpp"
#include "EcoBoceto.hpp"
#include "Rendimiento.hpp"
#include "Vista3D.hpp"

#include <algorithm>  // all_of
#include <cctype>     // isdigit
#include <chrono>     // tiempos por fotograma
#include <cmath>      // fmod: ángulo del giro
#include <csignal>    // Ctrl+C: terminar cerrando bien el vídeo de salida
#include <cstdlib>    // setenv: plataforma gráfica de Qt
#include <ctime>      // clock: uso de CPU del proceso
#include <filesystem> // comprobar que el archivo de entrada existe
#include <future>     // consulta a nvidia-smi en segundo plano
#include <thread>     // hardware_concurrency

#include <opencv2/core/ocl.hpp>            // OpenCL: finish

#include <opencv2/highgui/highgui.hpp>     // Ventanas, trackbars y teclado
#include <opencv2/imgcodecs/imgcodecs.hpp> // imwrite
#include <opencv2/videoio/videoio.hpp>     // VideoCapture y VideoWriter

const string VENTANA = "Composicion";
const string VENTANA_DEPURACION = "Depuracion";
const string VENTANA_CONTROLES = "Controles";
const double ANCHO_VISTA = 960; // ancho en pantalla de la composición (el vídeo exportado conserva su tamaño)
const int FOTOGRAMAS_BENCHMARK = 40; // fotogramas distintos que el benchmark carga en RAM
const size_t FOTOGRAMAS_RECIENTES = 10; // fotogramas que guarda la tecla b para comparar CPU y OpenCL
const Size TAM_VISTA_3D(1280, 720);     // ventana VTK (y vídeo de --salida-3d)
// Demo: área útil de la pantalla (1920x1050, sobre el panel de Plasma de 30 px) y barra de título de KWin (Breeze,
// 28 px y sin bordes laterales, medido con xprop _NET_FRAME_EXTENTS).
// shortcut: medidas fijas de esta pantalla; con otra pantalla, otro panel u otra decoración, cambiar estas constantes.
const int ANCHO_PANTALLA = 1920, ALTO_UTIL = 1050, BARRA_TITULO = 28, ANCHO_CONTROLES = 460;

using Reloj = chrono::steady_clock;

volatile sig_atomic_t detener = 0; // se activa con Ctrl+C

void mostrarAyuda(){
    cout << "Uso: ./vision.bin [cámara|vídeo] [--modo eco|siluetas] [--salida archivo.avi] [--sin-ventanas] [--opencl]" << endl
         << "                  [--2d] [--objeto plano|prisma] [--giro grados/s] [--salida-3d archivo.avi] [--sin-pausa]" << endl
         << "                  [--benchmark carpeta [--medidos N]]" << endl
         << "  cámara          índice de la webcam (por defecto 0)" << endl
         << "  vídeo           ruta de un archivo de vídeo" << endl
         << "  --modo          eco: eco temporal con boceto (por defecto); siluetas: modo experimental del interciclo" << endl
         << "  --salida        exporta la composición (.avi = MJPG, .mp4 = mp4v)" << endl
         << "  --sin-ventanas  procesa sin interfaz gráfica" << endl
         << "  --opencl        modo eco con el pipeline OpenCL (cv::UMat); con ventanas se cambia con la barrita OpenCL" << endl
         << "  --2d            modo eco en la ventana 2D clásica en lugar de la vista 3D (VTK)" << endl
         << "  --objeto        objeto 3D inicial: plano (por defecto) o prisma; --giro: grados por segundo (0 a 90)" << endl
         << "  --salida-3d     exporta la vista 3D; con --sin-ventanas se dibuja fuera de pantalla (EGL)" << endl
         << "  --sin-pausa     no espera 23 ms entre fotogramas (para medir los FPS máximos)" << endl
         << "  --benchmark     mide CPU vs OpenCL con " << FOTOGRAMAS_BENCHMARK << " fotogramas de la entrada y guarda"
         << " benchmark.md y .csv en la carpeta (--medidos: fotogramas medidos, 100 por defecto)" << endl
         << "Teclas: ESC/q salir | p/espacio pausar | g guardar imagen PNG | r preset de referencia (eco)"
         << " | b comparar CPU y OpenCL (eco) | f recapturar fondo (siluetas)" << endl
         << "Ventana 3D: ratón izq. gira, rueda acerca, centro desplaza | espacio pausa | b compara | g guarda | ESC sale"
         << " | r (VTK) recentra la cámara" << endl;
}

// Copia una imagen (gris o color) en la celda (fila, columna) de un lienzo de filas x columnas y le pone un título,
// como el lienzo de los Ejemplos 5, 6 y 7.
void pegarEnLienzo(Mat &lienzo, const Mat &imagen, int fila, int columna, const string &titulo, int filas = 2, int columnas = 2){
    Rect celda(columna * lienzo.cols / columnas, fila * lienzo.rows / filas, lienzo.cols / columnas, lienzo.rows / filas);
    Mat tmp;
    if(imagen.empty()){
        tmp = Mat::zeros(celda.size(), CV_8UC3);
    }else if(imagen.channels() == 1){
        cvtColor(imagen, tmp, COLOR_GRAY2BGR);
    }else{
        tmp = imagen;
    }
    tmp.copyTo(lienzo(celda));
    putText(lienzo, titulo, Point(celda.x + 10, celda.y + 30), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 255, 255), 2);
}

// ---------- Controles del modo eco: una ventana solo con trackbars, para no tapar el vídeo ----------

void fijarControlesEco(const EcoBoceto &eco){
    setTrackbarPos("Efecto", VENTANA_CONTROLES, eco.efectoActivo ? 1 : 0);
    setTrackbarPos("Boceto", VENTANA_CONTROLES, eco.boceto ? 1 : 0);
    setTrackbarPos("Capas", VENTANA_CONTROLES, eco.capas);
    setTrackbarPos("Separacion", VENTANA_CONTROLES, eco.separacion);
    setTrackbarPos("Peso actual", VENTANA_CONTROLES, eco.pesoActual);
    setTrackbarPos("CLAHE", VENTANA_CONTROLES, eco.clahe);
    setTrackbarPos("Mediana", VENTANA_CONTROLES, eco.mediana);
    setTrackbarPos("Bilateral", VENTANA_CONTROLES, eco.bilateral);
    setTrackbarPos("Morfologia", VENTANA_CONTROLES, eco.morfologia);
    setTrackbarPos("Kernel DoG", VENTANA_CONTROLES, eco.kernelPropio);
    setTrackbarPos("Peso DoG", VENTANA_CONTROLES, eco.pesoDoG);
    setTrackbarPos("Trazo", VENTANA_CONTROLES, eco.umbralTrazo);
    setTrackbarPos("Color", VENTANA_CONTROLES, eco.color);
}

void crearControlesEco(const EcoBoceto &eco, bool usarOpenCL, bool con3D, int objeto3D, int giro){
    namedWindow(VENTANA_CONTROLES, WINDOW_NORMAL);
    if(con3D){
        createTrackbar("Objeto 3D", VENTANA_CONTROLES, nullptr, 1);   // 0 = plano, 1 = prisma
        createTrackbar("Giro", VENTANA_CONTROLES, nullptr, 90);       // grados por segundo alrededor del eje vertical
        createTrackbar("Depuracion", VENTANA_CONTROLES, nullptr, 1);  // ventana 2D auxiliar con las etapas del boceto
        setTrackbarPos("Objeto 3D", VENTANA_CONTROLES, objeto3D);
        setTrackbarPos("Giro", VENTANA_CONTROLES, giro);
    }
    createTrackbar("OpenCL", VENTANA_CONTROLES, nullptr, 1); // 0 = pipeline CPU (Mat), 1 = pipeline GPU (UMat)
    setTrackbarPos("OpenCL", VENTANA_CONTROLES, usarOpenCL ? 1 : 0);
    createTrackbar("IPP", VENTANA_CONTROLES, nullptr, 1);    // CPU: 1 = OpenCV por defecto (IPP de Intel), 0 = sin IPP
    setTrackbarPos("IPP", VENTANA_CONTROLES, ipp::useIPP() ? 1 : 0);
    createTrackbar("Efecto", VENTANA_CONTROLES, nullptr, 1);
    createTrackbar("Boceto", VENTANA_CONTROLES, nullptr, 1);
    createTrackbar("Capas", VENTANA_CONTROLES, nullptr, 9);
    createTrackbar("Separacion", VENTANA_CONTROLES, nullptr, 10);
    createTrackbar("Peso actual", VENTANA_CONTROLES, nullptr, 100);
    createTrackbar("CLAHE", VENTANA_CONTROLES, nullptr, 40);
    createTrackbar("Mediana", VENTANA_CONTROLES, nullptr, 15);
    createTrackbar("Bilateral", VENTANA_CONTROLES, nullptr, 25);
    createTrackbar("Morfologia", VENTANA_CONTROLES, nullptr, 15);
    createTrackbar("Kernel DoG", VENTANA_CONTROLES, nullptr, 31);
    createTrackbar("Peso DoG", VENTANA_CONTROLES, nullptr, 50);  // g x 10: peso del kernel propio (10 = 1,0)
    createTrackbar("Trazo", VENTANA_CONTROLES, nullptr, 50);
    createTrackbar("Color", VENTANA_CONTROLES, nullptr, 100);
    fijarControlesEco(eco);
}

void leerControlesEco(EcoBoceto &eco){
    eco.efectoActivo = getTrackbarPos("Efecto", VENTANA_CONTROLES) == 1;
    eco.boceto = getTrackbarPos("Boceto", VENTANA_CONTROLES) == 1;
    eco.capas = getTrackbarPos("Capas", VENTANA_CONTROLES);
    eco.separacion = getTrackbarPos("Separacion", VENTANA_CONTROLES);
    eco.pesoActual = getTrackbarPos("Peso actual", VENTANA_CONTROLES);
    eco.clahe = getTrackbarPos("CLAHE", VENTANA_CONTROLES);
    eco.mediana = getTrackbarPos("Mediana", VENTANA_CONTROLES);
    eco.bilateral = getTrackbarPos("Bilateral", VENTANA_CONTROLES);
    eco.morfologia = getTrackbarPos("Morfologia", VENTANA_CONTROLES);
    eco.kernelPropio = getTrackbarPos("Kernel DoG", VENTANA_CONTROLES);
    eco.pesoDoG = getTrackbarPos("Peso DoG", VENTANA_CONTROLES);
    eco.umbralTrazo = getTrackbarPos("Trazo", VENTANA_CONTROLES);
    eco.color = getTrackbarPos("Color", VENTANA_CONTROLES);
}

// Lienzo 2x3 del modo eco: el original y lo que aporta cada filtro, en el orden del pipeline.
// E = EcoBoceto (CPU) o EcoBocetoOCL: con OpenCL, cada etapa se baja de la VRAM (copyTo a Mat) solo para mostrarla.
template<class E>
void lienzoEco(Mat &lienzo, const Mat &frame, const E &eco){
    if(lienzo.size() != Size(frame.cols * 3, frame.rows * 2)){
        lienzo = Mat::zeros(Size(frame.cols * 3, frame.rows * 2), CV_8UC3);
    }
    bool hayBoceto = eco.efectoActivo && eco.boceto && eco.trazos.size() == frame.size();
    Mat dog, papel, ecualizada, sinImpulsos, suavizada;
    if(hayBoceto){
        eco.respuesta.convertTo(dog, CV_8U, 4.0, 128); // respuesta 0 = gris medio; negativa = oscura
        bitwise_not(eco.trazos, papel);
        eco.ecualizada.copyTo(ecualizada);
        eco.sinImpulsos.copyTo(sinImpulsos);
        eco.suavizada.copyTo(suavizada);
    }
    pegarEnLienzo(lienzo, frame, 0, 0, "Original", 2, 3);
    pegarEnLienzo(lienzo, ecualizada, 0, 1, "1 CLAHE", 2, 3);
    pegarEnLienzo(lienzo, sinImpulsos, 0, 2, "2 Mediana", 2, 3);
    pegarEnLienzo(lienzo, suavizada, 1, 0, "3 Bilateral", 2, 3);
    pegarEnLienzo(lienzo, dog, 1, 1, "Kernel DoG propio", 2, 3);
    pegarEnLienzo(lienzo, papel, 1, 2, "4 Morfologia (trazo)", 2, 3);
}

// ---------- Controles del modo siluetas (interciclo, sin cambios) ----------

void crearControlesSiluetas(const GeneradorEstelas &generador){
    // Segmentación en la ventana de depuración (junto a la máscara); efecto en la de composición.
    createTrackbar("Umbral", VENTANA_DEPURACION, nullptr, 255);
    createTrackbar("Kernel", VENTANA_DEPURACION, nullptr, 31);
    createTrackbar("Canny", VENTANA_DEPURACION, nullptr, 100);
    createTrackbar("Relleno", VENTANA_DEPURACION, nullptr, 1);
    createTrackbar("Estelas", VENTANA, nullptr, 20);
    createTrackbar("Separacion", VENTANA, nullptr, 30);
    createTrackbar("Intensidad", VENTANA, nullptr, 100);
    createTrackbar("Borroso", VENTANA, nullptr, 30);
    createTrackbar("Difuminado", VENTANA, nullptr, 30);
    createTrackbar("Efecto", VENTANA, nullptr, 1);
    setTrackbarPos("Umbral", VENTANA_DEPURACION, generador.umbral);
    setTrackbarPos("Kernel", VENTANA_DEPURACION, generador.tamKernel);
    setTrackbarPos("Canny", VENTANA_DEPURACION, generador.canny);
    setTrackbarPos("Relleno", VENTANA_DEPURACION, generador.rellenoVertical ? 1 : 0);
    setTrackbarPos("Estelas", VENTANA, generador.maxEstelas);
    setTrackbarPos("Separacion", VENTANA, generador.separacion);
    setTrackbarPos("Intensidad", VENTANA, generador.intensidad);
    setTrackbarPos("Borroso", VENTANA, generador.borroso);
    setTrackbarPos("Difuminado", VENTANA, generador.difuminado);
    setTrackbarPos("Efecto", VENTANA, 1);
}

void leerControlesSiluetas(GeneradorEstelas &generador){
    generador.umbral = getTrackbarPos("Umbral", VENTANA_DEPURACION);
    generador.tamKernel = getTrackbarPos("Kernel", VENTANA_DEPURACION);
    generador.canny = getTrackbarPos("Canny", VENTANA_DEPURACION);
    generador.rellenoVertical = getTrackbarPos("Relleno", VENTANA_DEPURACION) == 1;
    generador.maxEstelas = getTrackbarPos("Estelas", VENTANA);
    generador.separacion = getTrackbarPos("Separacion", VENTANA);
    generador.intensidad = getTrackbarPos("Intensidad", VENTANA);
    generador.borroso = getTrackbarPos("Borroso", VENTANA);
    generador.difuminado = getTrackbarPos("Difuminado", VENTANA);
    generador.efectoActivo = getTrackbarPos("Efecto", VENTANA) == 1;
}

// Texto legible sobre cualquier fondo (incluso el papel blanco del boceto): contorno negro y relleno de color.
void escribir(Mat &vista, const string &texto, int fila, const Scalar &color){
    Point posicion(10, 30 + 28 * fila);
    putText(vista, texto, posicion, FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 0), 4);
    putText(vista, texto, posicion, FONT_HERSHEY_SIMPLEX, 0.6, color, 2);
}

double ms(Reloj::time_point a, Reloj::time_point b){ return chrono::duration<double, milli>(b - a).count(); }

int main(int argc, char *argv[]){
    // 1. Argumentos de la línea de comandos
    string entrada = "0";
    string archivoSalida;
    string modo = "eco";
    bool conVentanas = true;
    bool usarOpenCL = false; // pipeline del modo eco: false = CPU (Mat), true = OpenCL (UMat)
    string carpetaBenchmark;
    int medidos = 100;
    bool forzar2D = false, sinPausa = false;
    int objeto3D = Vista3D::PLANO;
    double giro = 0;          // grados por segundo
    string archivoSalida3D;
    for(int i = 1; i < argc; i++){
        string argumento = argv[i];
        if(argumento == "--salida"){
            if(i + 1 >= argc){
                cerr << "ERROR: falta el nombre del archivo después de --salida" << endl;
                return 1;
            }
            archivoSalida = argv[++i];
        }else if(argumento == "--modo"){
            if(i + 1 >= argc){
                cerr << "ERROR: falta el modo después de --modo (eco o siluetas)" << endl;
                return 1;
            }
            modo = argv[++i];
            if(modo != "eco" && modo != "siluetas"){
                cerr << "ERROR: modo desconocido " << modo << " (use eco o siluetas)" << endl;
                return 1;
            }
        }else if(argumento == "--sin-ventanas"){
            conVentanas = false;
        }else if(argumento == "--opencl"){
            usarOpenCL = true;
        }else if(argumento == "--2d"){
            forzar2D = true;
        }else if(argumento == "--sin-pausa"){
            sinPausa = true;
        }else if(argumento == "--objeto"){
            string nombre = i + 1 < argc ? argv[++i] : "";
            if(nombre != "plano" && nombre != "prisma"){
                cerr << "ERROR: --objeto necesita plano o prisma" << endl;
                return 1;
            }
            objeto3D = nombre == "prisma" ? Vista3D::PRISMA : Vista3D::PLANO;
        }else if(argumento == "--giro"){
            if(i + 1 >= argc || atof(argv[i + 1]) < 0 || atof(argv[i + 1]) > 90){
                cerr << "ERROR: --giro necesita los grados por segundo (0 a 90)" << endl;
                return 1;
            }
            giro = atof(argv[++i]);
        }else if(argumento == "--salida-3d"){
            if(i + 1 >= argc){
                cerr << "ERROR: falta el nombre del archivo después de --salida-3d" << endl;
                return 1;
            }
            archivoSalida3D = argv[++i];
        }else if(argumento == "--benchmark"){
            if(i + 1 >= argc){
                cerr << "ERROR: falta la carpeta de resultados después de --benchmark" << endl;
                return 1;
            }
            carpetaBenchmark = argv[++i];
        }else if(argumento == "--medidos"){
            if(i + 1 >= argc || atoi(argv[i + 1]) < 1){
                cerr << "ERROR: --medidos necesita un número entero positivo" << endl;
                return 1;
            }
            medidos = atoi(argv[++i]);
        }else if(argumento == "--ayuda" || argumento == "-h"){
            mostrarAyuda();
            return 0;
        }else if(argumento.rfind("--", 0) == 0){
            cerr << "ERROR: opción desconocida " << argumento << endl;
            mostrarAyuda();
            return 1;
        }else{
            entrada = argumento;
        }
    }
    bool modoEco = modo == "eco";
    if(usarOpenCL && !modoEco){
        cerr << "ERROR: --opencl solo existe en el modo eco" << endl;
        return 1;
    }
    if(!archivoSalida3D.empty() && (!modoEco || !Vista3D::disponible())){
        cerr << "ERROR: --salida-3d necesita el modo eco y un OpenCV con el módulo viz" << endl;
        return 1;
    }

    // 2. Fuente de vídeo: un número corto es el índice de una cámara; cualquier otra cosa, un archivo.
    bool esCamara = !entrada.empty() && entrada.size() <= 3 &&
                    all_of(entrada.begin(), entrada.end(), [](unsigned char c){ return isdigit(c) != 0; });
    if(!esCamara && !filesystem::exists(entrada)){
        cerr << "ERROR: el archivo de vídeo no existe: " << entrada << endl;
        return 1;
    }
    VideoCapture video;
    if(esCamara){
        video.open(stoi(entrada));
    }else{
        video.open(entrada);
    }
    if(!video.isOpened()){
        cerr << "ERROR: No se pudo abrir " << (esCamara ? "la cámara " : "el vídeo ") << entrada << endl;
        if(esCamara){
            cerr << "       Compruebe que la webcam esté conectada: ls /dev/video*" << endl;
        }
        return 1;
    }

    double fps = video.get(CAP_PROP_FPS);
    if(fps < 1 || fps > 240){
        fps = 30; // algunas cámaras informan 0 fps
    }
    cout << "Entrada: " << (esCamara ? "cámara " : "vídeo ") << entrada << " ("
         << video.get(CAP_PROP_FRAME_WIDTH) << "x" << video.get(CAP_PROP_FRAME_HEIGHT) << ", " << fps << " fps)" << endl;

    // Benchmark: carga fotogramas en RAM y mide los dos pipelines con ellos (Rendimiento.cpp).
    if(!carpetaBenchmark.empty()){
        vector<Mat> fotogramas;
        Mat f;
        while((int)fotogramas.size() < FOTOGRAMAS_BENCHMARK && video.read(f)){
            fotogramas.push_back(f.clone());
        }
        return ejecutarBenchmark(fotogramas, entrada, carpetaBenchmark, medidos);
    }

    // 3. Generadores. El modo eco no necesita fondo. El de siluetas, con cámara, espera 3 s antes de capturarlo.
    EcoBoceto eco;          // pipeline CPU; los trackbars escriben sus parámetros
    EcoBocetoOCL ecoOCL;    // pipeline OpenCL; recibe una copia de esos parámetros en cada fotograma
    GeneradorEstelas generador;
    int esperaFondo = esCamara ? (int)(3 * fps) : 0;

    // OpenCL se activa solo cuando se elige: en modo CPU el proceso no carga el runtime ni ocupa memoria de la GPU,
    // así la RAM y la VRAM de cada modo se pueden comparar.
    bool openCLActivado = false;
    auto activarOpenCL = [&](){
        if(!openCLActivado){
            openCLActivado = true;
            cout << "OpenCL: " << describirOpenCL() << endl;
            if(!ocl::useOpenCL()){
                cout << "AVISO: sin OpenCL, el pipeline UMat lo ejecuta la CPU (la T-API usa las funciones de CPU)." << endl;
            }
        }
    };
    if(modoEco){
        cout << "Modo eco: " << eco.capas << " capas cada " << eco.separacion << " fotogramas, boceto "
             << (eco.boceto ? "activado" : "desactivado") << "." << endl;
        cout << "Pipeline: " << (usarOpenCL ? "OpenCL (UMat)" : "CPU (Mat)") << endl;
        if(usarOpenCL){
            activarOpenCL();
        }
    }else{
        generador.iniciarCalibracion(esperaFondo);
        cout << "Modo siluetas (experimental). Calibrando el fondo: la escena debe estar VACÍA"
             << (esCamara ? " (tiene 3 s para salir del encuadre)." : " en los primeros fotogramas.") << endl;
    }

    // 4. Vista 3D (Etapa 3): en el modo eco con ventanas, la salida principal es una ventana VTK; con --sin-ventanas y
    //    --salida-3d, la escena se dibuja fuera de pantalla para exportarla.
    unique_ptr<Vista3D> vista3D;
    if(modoEco && ((conVentanas && !forzar2D) || !archivoSalida3D.empty())){
        if(Vista3D::disponible()){
            vista3D = make_unique<Vista3D>("Vista 3D", TAM_VISTA_3D, !conVentanas);
            cout << "Vista 3D: " << (conVentanas ? "ventana VTK" : "fuera de pantalla (EGL)") << ", "
                 << (objeto3D == Vista3D::PRISMA ? "prisma" : "plano") << ", VTK " << Vista3D::versionVTK() << endl;
        }else{
            cout << "AVISO: este OpenCV no tiene el módulo viz: se usa la ventana 2D." << endl;
        }
    }

    // 5. Interfaz: ventanas y trackbars, como en el Ejemplo 3 (se crean, se fija el valor y se leen en cada fotograma).
    if(conVentanas){
        // Con Qt bajo Wayland, WINDOW_AUTOSIZE mostraba la imagen en 1x1 (medido en CachyOS/KDE); por XWayland
        // (xcb) se ve completa. Si no hay XWayland, Qt usa Wayland. Si el usuario ya fijó la variable, se respeta.
        setenv("QT_QPA_PLATFORM", "xcb;wayland", 0);
        // Demo: el OpenCV 4.14 del proyecto usa GTK, y en Wayland un programa no puede colocar sus ventanas
        // (moveWindow no hace nada). Por XWayland sí puede. Si no hay XWayland, GTK usa Wayland y KWin las coloca.
        // Se sobrescribe porque las terminales de VS Code (Electron) heredan GDK_BACKEND=wayland.
        setenv("GDK_BACKEND", "x11,wayland", 1);
        if(!vista3D){ // con la vista 3D, la composición 2D no se muestra: la salida principal es la ventana VTK
            namedWindow(VENTANA, WINDOW_NORMAL);
            namedWindow(VENTANA_DEPURACION, WINDOW_NORMAL);
        }
        if(modoEco){
            crearControlesEco(eco, usarOpenCL, vista3D != nullptr, objeto3D, (int)giro);
        }else{
            crearControlesSiluetas(generador);
        }
        // Demo: resizeWindow fija el tamaño sin la barra de título y moveWindow coloca la esquina de la ventana.
        // WINDOW_NORMAL escala la imagen a la ventana y mantiene su proporción. Las ventanas que no existen (por
        // ejemplo, Composicion con la vista 3D) no cambian.
        int anchoDerecha = ANCHO_PANTALLA - ANCHO_CONTROLES, altoDerecha = ALTO_UTIL / 2 - BARRA_TITULO;
        moveWindow(VENTANA_CONTROLES, 0, 0);
        resizeWindow(VENTANA_CONTROLES, ANCHO_CONTROLES, ALTO_UTIL - BARRA_TITULO);
        moveWindow(VENTANA_DEPURACION, ANCHO_CONTROLES, 0);
        resizeWindow(VENTANA_DEPURACION, anchoDerecha, altoDerecha);
        moveWindow(VENTANA, ANCHO_CONTROLES, ALTO_UTIL / 2);
        resizeWindow(VENTANA, anchoDerecha, altoDerecha);
        mostrarAyuda();
    }

    signal(SIGINT, [](int){ detener = 1; });

    Mat frame, salida, vista, lienzo, lienzoReducido;
    UMat uEntrada, uSalida; // imágenes del pipeline OpenCL en la VRAM
    VideoWriter escritor, escritor3D;
    bool pausado = false, depuracionVisible = false;
    int procesados = 0;
    int pausa = sinPausa ? 1 : 23; // ms de espera por fotograma (23 = ritmo cómodo para ver un vídeo)
    double angulo = 0;             // giro acumulado del objeto 3D (grados)

    // Métricas del modo eco: tiempos de cada fotograma (resumen al salir) y promedios exponenciales (pantalla).
    vector<double> tSubida, tNucleo, tBajada, tTotal, tEscena, tPresentacion, tBucle;
    double mSubida = 0, mNucleo = 0, mBajada = 0, mBucle = 0, mEscena = 0, mPresentacion = 0;
    auto suavizar = [](double &media, double valor){ media = media == 0 ? valor : 0.9 * media + 0.1 * valor; };
    deque<Mat> recientes;  // últimos fotogramas: la tecla b compara CPU y OpenCL con ellos
    string comparativa;    // resultado de la tecla b
    future<EstadoGPU> consultaGPU; // nvidia-smi tarda ~50 ms: se consulta en segundo plano, cada segundo
    EstadoGPU gpu;
    Reloj::time_point proximaConsulta = Reloj::now(), inicioCPU = Reloj::now(), inicioIteracion, finEscena, proximoTexto;
    clock_t relojCPU = clock();
    double usoCPU = -1;

    while(!detener){
        // Duración de cada vuelta completa del bucle (leer, procesar, presentar, eventos): FPS reales.
        auto ahoraIteracion = Reloj::now();
        if(!pausado && inicioIteracion != Reloj::time_point()){
            tBucle.push_back(ms(inicioIteracion, ahoraIteracion));
            suavizar(mBucle, tBucle.back());
        }
        inicioIteracion = ahoraIteracion;
        if(!pausado){
            video >> frame;
            if(frame.empty()){
                break; // fin del vídeo o cámara desconectada (los ejemplos de clase no lo comprobaban)
            }
            if(esCamara){
                flip(frame, frame, 1); // efecto espejo, como en los Ejemplos 2 y 3
            }
            if(conVentanas){
                if(modoEco){
                    leerControlesEco(eco);
                    ipp::setUseIPP(getTrackbarPos("IPP", VENTANA_CONTROLES) == 1);
                    bool pedido = getTrackbarPos("OpenCL", VENTANA_CONTROLES) == 1;
                    if(pedido != usarOpenCL){ // cambio de pipeline: el eco empieza de nuevo con el otro
                        usarOpenCL = pedido;
                        eco.buffer.clear();
                        ecoOCL.buffer.clear();
                        tSubida.clear();
                        tNucleo.clear();
                        tBajada.clear();
                        tTotal.clear();
                        mSubida = mNucleo = mBajada = 0;
                        cout << "Pipeline: " << (usarOpenCL ? "OpenCL (UMat)" : "CPU (Mat)") << endl;
                        if(usarOpenCL){
                            activarOpenCL();
                        }
                    }
                }else{
                    leerControlesSiluetas(generador);
                }
            }

            bool estabaCalibrando = !modoEco && generador.cuentaCalibracion > 0;
            if(modoEco){
                // Pipeline activo, midiendo cada parte. ocl::finish(): las funciones con UMat solo encolan kernels.
                auto t0 = Reloj::now();
                Reloj::time_point t1, t2;
                if(usarOpenCL){
                    static_cast<ParametrosEco &>(ecoOCL) = eco; // los mismos parámetros que el pipeline CPU
                    frame.copyTo(uEntrada);                     // RAM -> VRAM
                    ocl::finish();
                    t1 = Reloj::now();
                    uSalida = ecoOCL.procesar(uEntrada);
                    ocl::finish();
                    t2 = Reloj::now();
                    uSalida.copyTo(salida);                     // VRAM -> RAM, para mostrar y exportar
                }else{
                    t1 = t0;
                    salida = eco.procesar(frame);
                    t2 = Reloj::now();
                }
                auto t3 = Reloj::now();
                tSubida.push_back(ms(t0, t1));
                tNucleo.push_back(ms(t1, t2));
                tBajada.push_back(ms(t2, t3));
                tTotal.push_back(ms(t0, t3));
                suavizar(mSubida, tSubida.back());
                suavizar(mNucleo, tNucleo.back());
                suavizar(mBajada, tBajada.back());
                if(conVentanas){
                    recientes.push_back(frame.clone());
                    if(recientes.size() > FOTOGRAMAS_RECIENTES){
                        recientes.pop_front();
                    }
                }
            }else{
                salida = generador.procesar(frame, video.get(CAP_PROP_POS_MSEC));
            }
            if(salida.empty()){
                cerr << "ERROR: fotograma no válido (se esperaba BGR de 8 bits)." << endl;
                break;
            }
            if(estabaCalibrando && generador.cuentaCalibracion == 0){
                cout << "Fondo calibrado en el fotograma " << generador.numeroFotograma << ". Ya puede entrar en la escena." << endl;
            }
            procesados++;

            // Exportación: el escritor se abre con el tamaño del primer fotograma.
            if(!archivoSalida.empty()){
                if(!escritor.isOpened()){
                    bool esMp4 = filesystem::path(archivoSalida).extension() == ".mp4";
                    int codec = esMp4 ? VideoWriter::fourcc('m', 'p', '4', 'v') : VideoWriter::fourcc('M', 'J', 'P', 'G');
                    if(!escritor.open(archivoSalida, codec, fps, salida.size())){
                        cerr << "ERROR: no se pudo crear el vídeo de salida " << archivoSalida << endl;
                        return 1;
                    }
                }
                escritor.write(salida);
            }
        }

        if(!conVentanas && !vista3D){
            continue;
        }

        // Recursos del sistema: uso de CPU del proceso (cada segundo) y GPU con nvidia-smi (en segundo plano).
        if(modoEco){
            if(Reloj::now() - inicioCPU >= chrono::seconds(1)){
                double real = ms(inicioCPU, Reloj::now()) / 1000.0;
                usoCPU = 100.0 * (clock() - relojCPU) / CLOCKS_PER_SEC / real / max(1u, thread::hardware_concurrency());
                inicioCPU = Reloj::now();
                relojCPU = clock();
            }
            if(consultaGPU.valid() && consultaGPU.wait_for(chrono::seconds(0)) == future_status::ready){
                gpu = consultaGPU.get();
            }
            if(!consultaGPU.valid() && Reloj::now() >= proximaConsulta){
                consultaGPU = async(launch::async, consultarGPU);
                proximaConsulta = Reloj::now() + chrono::seconds(1);
            }
        }

        // Líneas de estado del modo eco: se dibujan en la composición 2D o sobre la vista 3D.
        vector<pair<string, Scalar>> lineas;
        if(modoEco){
            const ParametrosEco &activo = usarOpenCL ? static_cast<const ParametrosEco &>(ecoOCL) : eco; // ya normalizados
            string estado = activo.efectoActivo ? format("Eco: N=%d  Delta=%d  w0=%.2f%s", activo.capas, activo.separacion,
                                                         activo.pesos(activo.capas)[0], activo.boceto ? "  | boceto" : "")
                                                : "Efecto desactivado";
            if(vista3D){
                estado += format("  | %s, giro %.0f grados/s", objeto3D == Vista3D::PRISMA ? "prisma" : "plano", giro);
            }
            lineas.push_back({estado, Scalar(0, 200, 255)});
            // Rendimiento del pipeline activo (promedio exponencial de los últimos fotogramas)
            double total = mSubida + mNucleo + mBajada;
            lineas.push_back({usarOpenCL ? format("%s: subida %.2f + nucleo %.2f + bajada %.2f = %.2f ms (%.0f FPS de proceso)",
                                                  ocl::useOpenCL() ? "OpenCL (UMat)" : "UMat SIN OpenCL (CPU)", mSubida,
                                                  mNucleo, mBajada, total, 1000.0 / total)
                                         : format("CPU (Mat, %s): %.2f ms (%.0f FPS de proceso)", ipp::useIPP() ? "IPP" : "sin IPP",
                                                  total, 1000.0 / total),
                              Scalar(0, 255, 0)});
            if(vista3D){
                lineas.push_back({format("Vista 3D: escena %.2f ms + %s %.2f ms | FPS reales %.0f", mEscena,
                                         conVentanas ? "presentacion" : "render y lectura", mPresentacion,
                                         mBucle > 0 ? 1000.0 / mBucle : 0.0),
                                  Scalar(255, 0, 255)});
            }
            string recursos = format("RAM %.0f MB | CPU %.0f %%", memoriaRAMMB(), usoCPU);
            if(gpu.uso >= 0){
                recursos += format(" | GPU %.0f %% %s | VRAM proceso %.0f MB", gpu.uso, gpu.estado.c_str(), gpu.memoriaMB);
            }
            if(!vista3D){
                recursos += format(" | bucle %.0f FPS", mBucle > 0 ? 1000.0 / mBucle : 0.0);
            }
            lineas.push_back({recursos, Scalar(255, 255, 0)});
            if(!comparativa.empty()){
                lineas.push_back({comparativa, Scalar(0, 255, 255)});
            }
            if(usarOpenCL && ocl::useOpenCL() && activo.boceto && activo.mediana > 5){
                lineas.push_back({"Mediana > 5: OpenCV no tiene version OpenCL, esa etapa se ejecuta en la CPU", Scalar(0, 0, 255)});
            }
            if(pausado && vista3D){
                lineas.push_back({"PAUSA (el objeto se puede seguir girando con el raton)", Scalar(0, 255, 255)});
            }
        }

        // Vista 3D: textura nueva, giro del objeto y presentación (o render fuera de pantalla para exportar).
        if(vista3D){
            auto ahora3D = Reloj::now();
            if(finEscena != Reloj::time_point()){
                angulo = fmod(angulo + giro * ms(finEscena, ahora3D) / 1000.0, 360.0); // θ += ω·Δt: no depende de los FPS
            }
            finEscena = ahora3D;
            if(conVentanas){
                objeto3D = getTrackbarPos("Objeto 3D", VENTANA_CONTROLES);
                giro = getTrackbarPos("Giro", VENTANA_CONTROLES);
            }
            if(ahora3D >= proximoTexto){ // el texto se rehace 5 veces por segundo, no en cada fotograma
                string texto;
                for(const auto &linea : lineas){
                    texto += linea.first + "\n";
                }
                vista3D->texto(texto);
                proximoTexto = ahora3D + chrono::milliseconds(200);
            }
            auto e0 = Reloj::now();
            vista3D->mostrar(salida, objeto3D, angulo); // una copia de la salida (ya en RAM) a la textura
            auto e1 = Reloj::now();
            Mat captura3D;
            if(conVentanas){
                vista3D->presentar();                   // render + intercambio de búferes + 1 ms de eventos
            }else{
                captura3D = vista3D->captura();         // fuera de pantalla: render + lectura de la imagen
            }
            auto e2 = Reloj::now();
            if(!pausado){
                tEscena.push_back(ms(e0, e1));
                tPresentacion.push_back(ms(e1, e2));
                suavizar(mEscena, tEscena.back());
                suavizar(mPresentacion, tPresentacion.back());
                if(!archivoSalida3D.empty()){
                    if(captura3D.empty()){
                        captura3D = vista3D->captura(); // en pantalla: vuelve a dibujar y lee la ventana
                    }
                    if(!escritor3D.isOpened()){
                        bool esMp4 = filesystem::path(archivoSalida3D).extension() == ".mp4";
                        int codec = esMp4 ? VideoWriter::fourcc('m', 'p', '4', 'v') : VideoWriter::fourcc('M', 'J', 'P', 'G');
                        if(!escritor3D.open(archivoSalida3D, codec, fps, captura3D.size())){
                            cerr << "ERROR: no se pudo crear el vídeo de la vista 3D " << archivoSalida3D << endl;
                            return 1;
                        }
                    }
                    escritor3D.write(captura3D);
                }
            }
            if(vista3D->cerrada()){
                break; // el usuario cerró la ventana VTK
            }
        }

        if(!conVentanas){
            continue;
        }

        // Composición 2D (sin vista 3D). Los avisos se dibujan solo en la vista, no en el vídeo exportado.
        if(!vista3D){
            resize(salida, vista, Size(), ANCHO_VISTA / salida.cols, ANCHO_VISTA / salida.cols); // más grande en pantalla
            for(size_t i = 0; i < lineas.size(); i++){
                escribir(vista, lineas[i].first, (int)i, lineas[i].second);
            }
            if(!modoEco && generador.cuentaCalibracion > 0){
                int segundos = (int)((generador.cuentaCalibracion + fps - 1) / fps); // cuenta regresiva en segundos (redondeo hacia arriba)
                putText(vista, "Calibrando fondo: salga de la escena (" + to_string(segundos) + " s)",
                        Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 0, 255), 2);
            }
            if(pausado){
                putText(vista, "PAUSA", Point(10, vista.rows - 20), FONT_HERSHEY_SIMPLEX, 0.9, Scalar(0, 255, 255), 2);
            }
            imshow(VENTANA, vista);
        }

        // Ventana de depuración: etapas del boceto (eco) o máscara y fondo (siluetas). Con la vista 3D es opcional
        // (barrita Depuracion): en modo OpenCL baja cinco imágenes intermedias más de la VRAM en cada fotograma.
        bool conDepuracion = !vista3D || getTrackbarPos("Depuracion", VENTANA_CONTROLES) == 1;
        if(conDepuracion){
            if(modoEco){
                if(usarOpenCL){
                    lienzoEco(lienzo, frame, ecoOCL);
                }else{
                    lienzoEco(lienzo, frame, eco);
                }
            }else{
                if(lienzo.size() != Size(frame.cols * 2, frame.rows * 2)){
                    lienzo = Mat::zeros(Size(frame.cols * 2, frame.rows * 2), CV_8UC3);
                }
                pegarEnLienzo(lienzo, frame, 0, 0, "Original");
                Mat mascaraVista; // máscara en blanco y, encima, los bordes de Canny que se le añadieron en rojo
                cvtColor(generador.mascaraActual, mascaraVista, COLOR_GRAY2BGR);
                if(generador.bordesActuales.size() == mascaraVista.size()){ // con una máscara vacía, setTo pintaría todo
                    mascaraVista.setTo(Scalar(0, 0, 255), generador.bordesActuales);
                }
                pegarEnLienzo(lienzo, mascaraVista, 0, 1, "Mascara + bordes Canny (rojo)");
                pegarEnLienzo(lienzo, generador.cambioFotogramas, 1, 0, "Cambio entre fotogramas (Ej. 5)");
                pegarEnLienzo(lienzo, generador.fondo, 1, 1, "Fondo de referencia");
            }
            resize(lienzo, lienzoReducido, Size(), 0.5, 0.5);
            imshow(VENTANA_DEPURACION, lienzoReducido);
            depuracionVisible = true;
        }else if(depuracionVisible){
            destroyWindow(VENTANA_DEPURACION);
            depuracionVisible = false;
        }

        int tecla = waitKey(pausa);
        if(vista3D){
            int k = vista3D->tecla(); // en la ventana VTK solo se atienden estas teclas; las demás las usa VTK
            if(k == 27 || k == ' ' || k == 'b' || k == 'g'){
                tecla = k;
            }
        }
        if(tecla == 27 || tecla == 'q'){
            break;
        }else if(tecla == 'p' || tecla == ' '){
            pausado = !pausado;
        }else if(tecla == 'f' && !modoEco){
            generador.iniciarCalibracion(esperaFondo);
            cout << "Recapturando el fondo: deje la escena vacía." << endl;
        }else if(tecla == 'r' && modoEco){
            eco.presetReferencia();
            fijarControlesEco(eco); // si no, el siguiente fotograma volvería a leer los valores anteriores
            cout << "Preset de referencia: 5 capas cada 2 fotogramas, pesos iguales (1/5), sin boceto." << endl;
        }else if(tecla == 'b' && modoEco && !recientes.empty()){
            // Comparación controlada: los mismos fotogramas recientes y parámetros, primero CPU y luego OpenCL.
            // Nunca se ejecutan los dos pipelines en el bucle de vídeo: eso alteraría los FPS que se muestran.
            if(vista3D){
                vista3D->texto("Midiendo CPU y OpenCL con los ultimos fotogramas...");
                vista3D->presentar();
            }else{
                escribir(vista, "Midiendo CPU y OpenCL con los ultimos fotogramas...", 3, Scalar(0, 255, 255));
                imshow(VENTANA, vista);
                waitKey(1);
            }
            // La CPU se mide con y sin IPP: el speedup se calcula contra la más rápida de las dos.
            ParametrosEco p = eco;
            p.normalizarParametros();
            vector<Mat> muestra(recientes.begin(), recientes.end());
            activarOpenCL();
            bool ipp = ipp::useIPP();
            ipp::setUseIPP(true);
            Medicion cIPP = medirPipeline(false, muestra, p, 30, 0, 10);
            ipp::setUseIPP(false);
            Medicion cSinIPP = medirPipeline(false, muestra, p, 30, 0, 10);
            ipp::setUseIPP(ipp);
            Medicion g = medirPipeline(true, muestra, p, 30, 0, 10);
            double mejorCPU = min(cIPP.total.mediana, cSinIPP.total.mediana);
            comparativa = format("[b] %dx%d k=%d d=%d: CPU %.1f (IPP) / %.1f (sin IPP) ms | OpenCL %.1f ms | x%.1f%s",
                                 muestra[0].cols, muestra[0].rows, p.kernelPropio, p.bilateral, cIPP.total.mediana,
                                 cSinIPP.total.mediana, g.total.mediana, mejorCPU / g.total.mediana,
                                 ocl::useOpenCL() ? "" : " (SIN OpenCL)");
            cout << comparativa << " (OpenCL: subida " << format("%.2f", g.subida.mediana) << " + núcleo "
                 << format("%.2f", g.nucleo.mediana) << " + bajada " << format("%.2f", g.bajada.mediana) << " ms)" << endl;
            proximoTexto = Reloj::now(); // muestra el resultado enseguida en la vista 3D
        }else if(tecla == 'g'){
            string nombre = "captura_" + to_string(procesados) + ".png";
            if(imwrite(nombre, salida)){
                cout << "Imagen guardada: " << nombre << endl;
            }else{
                cerr << "ERROR: no se pudo guardar " << nombre << endl;
            }
            if(vista3D && imwrite("captura3d_" + to_string(procesados) + ".png", vista3D->captura())){
                cout << "Vista 3D guardada: captura3d_" << procesados << ".png" << endl;
            }
        }
    }

    video.release();
    escritor.release(); // cierra el archivo de salida (también al salir con Ctrl+C)
    escritor3D.release();
    if(conVentanas){
        destroyAllWindows();
    }

    cout << "Fotogramas procesados: " << procesados << endl;
    if(!archivoSalida.empty() && procesados > 0){
        cout << "Vídeo exportado: " << archivoSalida << endl;
    }
    if(!archivoSalida3D.empty() && procesados > 0){
        cout << "Vista 3D exportada: " << archivoSalida3D << endl;
    }
    // Resumen del pipeline activo, sin los primeros fotogramas (compilación JIT de OpenCL y llenado del búfer).
    if(modoEco && !tTotal.empty()){
        size_t desde = tTotal.size() > (size_t)CALENTAMIENTO ? CALENTAMIENTO : 0;
        auto mediana = [&](const vector<double> &v){ return estadistica(vector<double>(v.begin() + desde, v.end())).mediana; };
        double total = mediana(tTotal);
        cout << "Rendimiento " << (usarOpenCL ? "OpenCL (UMat)" : (ipp::useIPP() ? "CPU (Mat, IPP)" : "CPU (Mat, sin IPP)"))
             << ", mediana de " << tTotal.size() - desde
             << " fotogramas: subida " << format("%.2f", mediana(tSubida)) << " + núcleo " << format("%.2f", mediana(tNucleo))
             << " + bajada " << format("%.2f", mediana(tBajada)) << " = " << format("%.2f", total) << " ms ("
             << format("%.1f", 1000.0 / total) << " FPS del pipeline)" << endl;
        cout << "Primer fotograma: " << format("%.1f", tTotal[0]) << " ms (incluye compilar o cargar los kernels OpenCL y "
             << "reservar memoria)" << endl;
        if(vista3D && !tEscena.empty()){
            cout << "Vista 3D (" << (objeto3D == Vista3D::PRISMA ? "prisma" : "plano") << "): escena (textura nueva) "
                 << format("%.2f", mediana(tEscena)) << " ms | "
                 << (conVentanas ? "presentación (render + intercambio de búferes + 1 ms de eventos) "
                                 : "render + lectura (fuera de pantalla) ")
                 << format("%.2f", mediana(tPresentacion)) << " ms" << endl;
        }
        if(tBucle.size() > (size_t)CALENTAMIENTO){
            double bucle = estadistica(vector<double>(tBucle.begin() + CALENTAMIENTO, tBucle.end())).mediana;
            cout << "Bucle completo (FPS reales): " << format("%.2f", bucle) << " ms -> " << format("%.1f", 1000.0 / bucle)
                 << " FPS" << (conVentanas && !sinPausa ? " (con la espera de " + to_string(pausa) + " ms por fotograma)" : "")
                 << endl;
        }
        EstadoGPU final = consultarGPU();
        cout << "Memoria: RAM pico (VmHWM) " << format("%.1f", memoriaRAMMB("VmHWM:")) << " MB | VRAM del proceso "
             << (final.memoriaMB >= 0 ? format("%.0f MB", final.memoriaMB) : string("no medible (sin nvidia-smi)")) << endl;
    }
    return 0;
}
