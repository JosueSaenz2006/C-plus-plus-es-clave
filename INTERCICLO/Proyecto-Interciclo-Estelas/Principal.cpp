// Principal.cpp
// Proyecto interciclo - Visión por Computador (UPS, Cuenca)
// Sistema de generación de estelas temporales mediante segmentación y análisis de movimiento en vídeo.
//
// Uso:
//   ./vision.bin                                    webcam 0
//   ./vision.bin 1                                  webcam 1
//   ./vision.bin video.mp4                          archivo de vídeo
//   ./vision.bin video.mp4 --salida estelas.avi     además exporta la composición
//   ./vision.bin video.mp4 --sin-ventanas --salida estelas.avi   sin interfaz gráfica
//
// Teclas: ESC/q salir | f recapturar fondo | p/espacio pausar | g guardar imagen PNG

#include "Utilidades.hpp"

#include <algorithm>  // all_of
#include <cctype>     // isdigit
#include <csignal>    // Ctrl+C: terminar cerrando bien el vídeo de salida
#include <cstdlib>    // setenv: plataforma gráfica de Qt
#include <filesystem> // comprobar que el archivo de entrada existe

#include <opencv2/highgui/highgui.hpp>     // Ventanas, trackbars y teclado
#include <opencv2/imgcodecs/imgcodecs.hpp> // imwrite
#include <opencv2/videoio/videoio.hpp>     // VideoCapture y VideoWriter

const string VENTANA = "Composicion";
const string VENTANA_DEPURACION = "Depuracion";
const double ANCHO_VISTA = 960; // ancho en pantalla de la composición (el vídeo exportado conserva su tamaño)

volatile sig_atomic_t detener = 0; // se activa con Ctrl+C

void mostrarAyuda(){
    cout << "Uso: ./vision.bin [cámara|vídeo] [--salida archivo.avi] [--sin-ventanas]" << endl
         << "  cámara          índice de la webcam (por defecto 0)" << endl
         << "  vídeo           ruta de un archivo de vídeo" << endl
         << "  --salida        exporta la composición (.avi = MJPG, .mp4 = mp4v)" << endl
         << "  --sin-ventanas  procesa sin interfaz gráfica" << endl
         << "Teclas: ESC/q salir | f recapturar fondo | p/espacio pausar | g guardar imagen PNG" << endl;
}

// Copia una imagen (gris o color) en la celda (fila, columna) del lienzo 2x2 y le pone un título,
// como el lienzo de los Ejemplos 5, 6 y 7.
void pegarEnLienzo(Mat &lienzo, const Mat &imagen, int fila, int columna, const string &titulo){
    Rect celda(columna * lienzo.cols / 2, fila * lienzo.rows / 2, lienzo.cols / 2, lienzo.rows / 2);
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

int main(int argc, char *argv[]){
    // 1. Argumentos de la línea de comandos
    string entrada = "0";
    string archivoSalida;
    bool conVentanas = true;
    for(int i = 1; i < argc; i++){
        string argumento = argv[i];
        if(argumento == "--salida"){
            if(i + 1 >= argc){
                cerr << "ERROR: falta el nombre del archivo después de --salida" << endl;
                return 1;
            }
            archivoSalida = argv[++i];
        }else if(argumento == "--sin-ventanas"){
            conVentanas = false;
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

    // 3. Generador de estelas. Con cámara se esperan 3 s antes de capturar el fondo para salir de la escena.
    GeneradorEstelas generador;
    int esperaFondo = esCamara ? (int)(3 * fps) : 0;
    generador.iniciarCalibracion(esperaFondo);
    cout << "Calibrando el fondo: la escena debe estar VACÍA"
         << (esCamara ? " (tiene 3 s para salir del encuadre)." : " en los primeros fotogramas.") << endl;

    // 4. Interfaz: ventanas y trackbars, como en el Ejemplo 3 (se crean, se fija el valor y se leen en cada fotograma).
    if(conVentanas){
        // Con Qt bajo Wayland, WINDOW_AUTOSIZE mostraba la imagen en 1x1 (medido en CachyOS/KDE); por XWayland
        // (xcb) se ve completa. Si no hay XWayland, Qt usa Wayland. Si el usuario ya fijó la variable, se respeta.
        setenv("QT_QPA_PLATFORM", "xcb;wayland", 0);
        namedWindow(VENTANA, WINDOW_AUTOSIZE);
        namedWindow(VENTANA_DEPURACION, WINDOW_AUTOSIZE);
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
        mostrarAyuda();
    }

    signal(SIGINT, [](int){ detener = 1; });

    Mat frame, salida, vista, lienzo, lienzoReducido;
    VideoWriter escritor;
    bool pausado = false;
    int procesados = 0;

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

            bool estabaCalibrando = generador.cuentaCalibracion > 0;
            salida = generador.procesar(frame, video.get(CAP_PROP_POS_MSEC));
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

        // Ventana principal: composición. Los avisos se dibujan solo en la vista, no en el vídeo exportado.
        resize(salida, vista, Size(), ANCHO_VISTA / salida.cols, ANCHO_VISTA / salida.cols); // más grande en pantalla
        if(generador.cuentaCalibracion > 0){
            int segundos = (int)((generador.cuentaCalibracion + fps - 1) / fps); // cuenta regresiva en segundos (redondeo hacia arriba)
            putText(vista, "Calibrando fondo: salga de la escena (" + to_string(segundos) + " s)",
                    Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 0, 255), 2);
        }
        if(pausado){
            putText(vista, "PAUSA", Point(10, 60), FONT_HERSHEY_SIMPLEX, 0.9, Scalar(0, 255, 255), 2);
        }
        imshow(VENTANA, vista);

        // Ventana de depuración: original, máscara, cambio entre fotogramas y fondo en un lienzo 2x2.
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
        resize(lienzo, lienzoReducido, Size(), 0.5, 0.5);
        imshow(VENTANA_DEPURACION, lienzoReducido);

        int tecla = waitKey(23);
        if(tecla == 27 || tecla == 'q'){
            break;
        }else if(tecla == 'p' || tecla == ' '){
            pausado = !pausado;
        }else if(tecla == 'f'){
            generador.iniciarCalibracion(esperaFondo);
            cout << "Recapturando el fondo: deje la escena vacía." << endl;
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
    return 0;
}
