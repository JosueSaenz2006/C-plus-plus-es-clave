// Principal.cpp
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
//
// Teclas: ESC/q salir | p/espacio pausar | g guardar imagen PNG | r preset de referencia (eco)
//         b comparar CPU y OpenCL (eco) | f recapturar fondo (siluetas)

#include "Utilidades.hpp"
#include "EcoBoceto.hpp"
#include "Rendimiento.hpp"

#include <algorithm>  // all_of
#include <cctype>     // isdigit
#include <chrono>     // tiempos por fotograma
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

using Reloj = chrono::steady_clock;

volatile sig_atomic_t detener = 0; // se activa con Ctrl+C

void mostrarAyuda(){
    cout << "Uso: ./vision.bin [cámara|vídeo] [--modo eco|siluetas] [--salida archivo.avi] [--sin-ventanas] [--opencl]" << endl
         << "                  [--benchmark carpeta [--medidos N]]" << endl
         << "  cámara          índice de la webcam (por defecto 0)" << endl
         << "  vídeo           ruta de un archivo de vídeo" << endl
         << "  --modo          eco: eco temporal con boceto (por defecto); siluetas: modo experimental del interciclo" << endl
         << "  --salida        exporta la composición (.avi = MJPG, .mp4 = mp4v)" << endl
         << "  --sin-ventanas  procesa sin interfaz gráfica" << endl
         << "  --opencl        modo eco con el pipeline OpenCL (cv::UMat); con ventanas se cambia con la barrita OpenCL" << endl
         << "  --benchmark     mide CPU vs OpenCL con " << FOTOGRAMAS_BENCHMARK << " fotogramas de la entrada y guarda"
         << " benchmark.md y .csv en la carpeta (--medidos: fotogramas medidos, 100 por defecto)" << endl
         << "Teclas: ESC/q salir | p/espacio pausar | g guardar imagen PNG | r preset de referencia (eco)"
         << " | b comparar CPU y OpenCL (eco) | f recapturar fondo (siluetas)" << endl;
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
    setTrackbarPos("Trazo", VENTANA_CONTROLES, eco.umbralTrazo);
    setTrackbarPos("Color", VENTANA_CONTROLES, eco.color);
}

void crearControlesEco(const EcoBoceto &eco, bool usarOpenCL){
    namedWindow(VENTANA_CONTROLES, WINDOW_AUTOSIZE);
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

    // 4. Interfaz: ventanas y trackbars, como en el Ejemplo 3 (se crean, se fija el valor y se leen en cada fotograma).
    if(conVentanas){
        // Con Qt bajo Wayland, WINDOW_AUTOSIZE mostraba la imagen en 1x1 (medido en CachyOS/KDE); por XWayland
        // (xcb) se ve completa. Si no hay XWayland, Qt usa Wayland. Si el usuario ya fijó la variable, se respeta.
        setenv("QT_QPA_PLATFORM", "xcb;wayland", 0);
        namedWindow(VENTANA, WINDOW_AUTOSIZE);
        namedWindow(VENTANA_DEPURACION, WINDOW_AUTOSIZE);
        if(modoEco){
            crearControlesEco(eco, usarOpenCL);
        }else{
            crearControlesSiluetas(generador);
        }
        mostrarAyuda();
    }

    signal(SIGINT, [](int){ detener = 1; });

    Mat frame, salida, vista, lienzo, lienzoReducido;
    UMat uEntrada, uSalida; // imágenes del pipeline OpenCL en la VRAM
    VideoWriter escritor;
    bool pausado = false;
    int procesados = 0;

    // Métricas del modo eco: tiempos de cada fotograma (resumen al salir) y promedios exponenciales (pantalla).
    vector<double> tSubida, tNucleo, tBajada, tTotal;
    double mSubida = 0, mNucleo = 0, mBajada = 0, mBucle = 0;
    auto suavizar = [](double &media, double valor){ media = media == 0 ? valor : 0.9 * media + 0.1 * valor; };
    deque<Mat> recientes;  // últimos fotogramas: la tecla b compara CPU y OpenCL con ellos
    string comparativa;    // resultado de la tecla b
    future<EstadoGPU> consultaGPU; // nvidia-smi tarda ~50 ms: se consulta en segundo plano, cada segundo
    EstadoGPU gpu;
    Reloj::time_point proximaConsulta = Reloj::now(), inicioCPU = Reloj::now(), finBucle;
    clock_t relojCPU = clock();
    double usoCPU = -1;

    while(!detener){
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

        if(!conVentanas){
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

        // Ventana principal: composición. Los avisos se dibujan solo en la vista, no en el vídeo exportado.
        resize(salida, vista, Size(), ANCHO_VISTA / salida.cols, ANCHO_VISTA / salida.cols); // más grande en pantalla
        if(modoEco){
            const ParametrosEco &activo = usarOpenCL ? static_cast<const ParametrosEco &>(ecoOCL) : eco; // ya normalizados
            string estado = activo.efectoActivo ? format("Eco: N=%d  Delta=%d  w0=%.2f%s", activo.capas, activo.separacion,
                                                         activo.pesos(activo.capas)[0], activo.boceto ? "  | boceto" : "")
                                                : "Efecto desactivado";
            escribir(vista, estado, 0, Scalar(0, 200, 255));
            // Rendimiento del pipeline activo (promedio exponencial de los últimos fotogramas)
            double total = mSubida + mNucleo + mBajada;
            string tiempo = usarOpenCL ? format("%s: subida %.2f + nucleo %.2f + bajada %.2f = %.2f ms (%.0f FPS)",
                                                ocl::useOpenCL() ? "OpenCL (UMat)" : "UMat SIN OpenCL (CPU)", mSubida,
                                                mNucleo, mBajada, total, 1000.0 / total)
                                       : format("CPU (Mat, %s): %.2f ms (%.0f FPS)", ipp::useIPP() ? "IPP" : "sin IPP", total,
                                                1000.0 / total);
            escribir(vista, tiempo, 1, Scalar(0, 255, 0));
            string recursos = format("RAM %.0f MB | CPU %.0f %%", memoriaRAMMB(), usoCPU);
            if(gpu.uso >= 0){
                recursos += format(" | GPU %.0f %% %s | VRAM proceso %.0f MB", gpu.uso, gpu.estado.c_str(), gpu.memoriaMB);
            }
            recursos += format(" | bucle %.0f FPS", mBucle > 0 ? 1000.0 / mBucle : 0.0);
            escribir(vista, recursos, 2, Scalar(255, 255, 0));
            if(!comparativa.empty()){
                escribir(vista, comparativa, 3, Scalar(0, 255, 255));
            }
            if(usarOpenCL && ocl::useOpenCL() && activo.boceto && activo.mediana > 5){
                escribir(vista, "Mediana > 5: OpenCV no tiene version OpenCL, esa etapa se ejecuta en la CPU", 4,
                         Scalar(0, 0, 255));
            }
        }else if(generador.cuentaCalibracion > 0){
            int segundos = (int)((generador.cuentaCalibracion + fps - 1) / fps); // cuenta regresiva en segundos (redondeo hacia arriba)
            putText(vista, "Calibrando fondo: salga de la escena (" + to_string(segundos) + " s)",
                    Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 0, 255), 2);
        }
        if(pausado){
            putText(vista, "PAUSA", Point(10, vista.rows - 20), FONT_HERSHEY_SIMPLEX, 0.9, Scalar(0, 255, 255), 2);
        }
        imshow(VENTANA, vista);

        // Ventana de depuración: etapas del boceto (eco) o máscara y fondo (siluetas).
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

        int tecla = waitKey(23);
        auto ahora = Reloj::now();
        if(!pausado && finBucle != Reloj::time_point()){
            suavizar(mBucle, ms(finBucle, ahora)); // FPS reales de la ventana: cámara + proceso + pantalla
        }
        finBucle = ahora;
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
            escribir(vista, "Midiendo CPU y OpenCL con los ultimos fotogramas...", 3, Scalar(0, 255, 255));
            imshow(VENTANA, vista);
            waitKey(1);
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
        }else if(tecla == 'g'){
            string nombre = "captura_" + to_string(procesados) + ".png";
            if(imwrite(nombre, salida)){
                cout << "Imagen guardada: " << nombre << endl;
            }else{
                cerr << "ERROR: no se pudo guardar " << nombre << endl;
            }
        }
    }

    video.release();
    escritor.release(); // cierra el archivo de salida (también al salir con Ctrl+C)
    if(conVentanas){
        destroyAllWindows();
    }

    cout << "Fotogramas procesados: " << procesados << endl;
    if(!archivoSalida.empty() && procesados > 0){
        cout << "Vídeo exportado: " << archivoSalida << endl;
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
        EstadoGPU final = consultarGPU();
        cout << "Memoria: RAM pico (VmHWM) " << format("%.1f", memoriaRAMMB("VmHWM:")) << " MB | VRAM del proceso "
             << (final.memoriaMB >= 0 ? format("%.0f MB", final.memoriaMB) : string("no medible (sin nvidia-smi)")) << endl;
    }
    return 0;
}
