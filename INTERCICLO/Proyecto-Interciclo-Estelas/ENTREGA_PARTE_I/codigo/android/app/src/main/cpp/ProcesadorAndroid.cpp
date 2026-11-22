// ProcesadorAndroid.cpp
// Adaptación de la cámara de Android al núcleo del escritorio. El algoritmo no se repite aquí: cada fotograma pasa por
// EcoBocetoT<Mat> o EcoBocetoT<UMat> (o por GeneradorEstelas), igual que en vision.bin.
#include "ProcesadorAndroid.hpp"
#include "Rendimiento.hpp"

#include <chrono>
#include <fstream>
#include <sstream>

#include <opencv2/core/ocl.hpp>
#include <opencv2/imgcodecs.hpp>

using Reloj = chrono::steady_clock;

static double ms(Reloj::time_point a, Reloj::time_point b){
    return chrono::duration<double, milli>(b - a).count();
}

vector<int> ProcesadorAndroid::parametros() const{
    vector<int> p(N_PARAMETROS);
    p[P_CAPAS] = cpu.capas;
    p[P_SEPARACION] = cpu.separacion;
    p[P_PESO] = cpu.pesoActual;
    p[P_EFECTO] = cpu.efectoActivo;
    p[P_BOCETO] = cpu.boceto;
    p[P_CLAHE] = cpu.clahe;
    p[P_MEDIANA] = cpu.mediana;
    p[P_BILATERAL] = cpu.bilateral;
    p[P_MORFOLOGIA] = cpu.morfologia;
    p[P_KERNEL] = cpu.kernelPropio;
    p[P_TRAZO] = cpu.umbralTrazo;
    p[P_COLOR] = cpu.color;
    p[P_OPENCL] = openCL;
    p[P_VISTA] = vista;
    p[P_MODO] = modo;
    p[P_FONDO] = fondo;
    p[P_PESO_DOG] = cpu.pesoDoG;
    return p;
}

void ProcesadorAndroid::fijarParametros(const vector<int> &p){
    CV_Assert(p.size() == N_PARAMETROS);
    cpu.capas = p[P_CAPAS];
    cpu.separacion = p[P_SEPARACION];
    cpu.pesoActual = p[P_PESO];
    cpu.efectoActivo = p[P_EFECTO] != 0;
    cpu.boceto = p[P_BOCETO] != 0;
    cpu.clahe = p[P_CLAHE];
    cpu.mediana = p[P_MEDIANA];
    cpu.bilateral = p[P_BILATERAL];
    cpu.morfologia = p[P_MORFOLOGIA];
    cpu.kernelPropio = p[P_KERNEL];
    cpu.umbralTrazo = p[P_TRAZO];
    cpu.color = p[P_COLOR];
    cpu.pesoDoG = p[P_PESO_DOG];
    cpu.normalizarParametros(); // la interfaz puede enviar valores fuera de rango

    int pedido = std::clamp(p[P_MODO], (int)MODO_ECO, (int)MODO_SILUETAS);
    if(pedido == MODO_SILUETAS && (modo != MODO_SILUETAS || p[P_FONDO] != fondo)){
        siluetas.iniciarCalibracion(ESPERA_FONDO);
    }
    // Cambio de pipeline o de modo: el eco empieza de nuevo, como al cambiar el trackbar OpenCL en el escritorio.
    if((p[P_OPENCL] != 0) != openCL || pedido != modo){
        cpu.buffer.clear();
        gpu.buffer.clear();
    }
    openCL = p[P_OPENCL] != 0;
    modo = pedido;
    fondo = p[P_FONDO];
    vista = std::clamp(p[P_VISTA], (int)VISTA_ESTELAS, (int)VISTA_ETAPAS);
}

// Copia la imagen, escalada, en una celda del lienzo BGR y escribe el título encima.
static void pegar(Mat &lienzo, const Mat &imagen, Rect celda, const string &titulo){
    if(!imagen.empty()){
        Mat t;
        resize(imagen, t, celda.size(), 0, 0, INTER_AREA);
        if(t.channels() == 1){
            cvtColor(t, t, COLOR_GRAY2BGR);
        }
        t.copyTo(lienzo(celda));
    }
    double escala = std::max(0.35, celda.height / 400.0);
    putText(lienzo, titulo, celda.tl() + Point(4, (int)(20 * escala) + 2), FONT_HERSHEY_SIMPLEX, escala,
            Scalar(0, 255, 255), 1, LINE_AA);
}

// Celda i de una cuadrícula 3 x 3: cada una mide un tercio del fotograma, así conserva su proporción.
static Rect celda3x3(Size s, int i){
    return Rect(i % 3 * s.width / 3, i / 3 * s.height / 3, s.width / 3, s.height / 3);
}

// Vista de etapas del boceto, en el orden del pipeline. Con OpenCL cada etapa se baja de la memoria del dispositivo
// (copyTo) solo para mostrarla, como la ventana de depuración del escritorio.
template<class E>
static void etapasEco(const E &eco, const Mat &original, const Mat &salida, Mat &lienzo){
    Mat gris, clahe, mediana, bilateral, dog, papel, boceto;
    if(eco.efectoActivo && eco.boceto && eco.trazos.size() == original.size()){
        eco.gris.copyTo(gris);
        eco.ecualizada.copyTo(clahe);
        eco.sinImpulsos.copyTo(mediana);
        eco.suavizada.copyTo(bilateral);
        eco.respuesta.convertTo(dog, CV_8U, 4.0, 128); // respuesta 0 = gris medio; negativa = oscura
        bitwise_not(eco.trazos, papel);
        eco.bocetoActual.copyTo(boceto);
    }
    const Mat celdas[] = {original, gris, clahe, mediana, bilateral, dog, papel, boceto, salida};
    const char *titulos[] = {"Original", "Gris", "1 CLAHE", "2 Mediana", "3 Bilateral", "Kernel DoG propio",
                             "4 Morfologia (trazo)", "Boceto", "Estelas"};
    for(int i = 0; i < 9; i++){
        pegar(lienzo, celdas[i], celda3x3(lienzo.size(), i), titulos[i]);
    }
}

static void etapasSiluetas(const GeneradorEstelas &g, const Mat &original, const Mat &salida, Mat &lienzo){
    const Mat celdas[] = {original, g.mascaraActual, g.bordesActuales, g.cambioFotogramas, g.fondo, salida};
    const char *titulos[] = {"Original", "Mascara", "Bordes Canny", "Cambio entre fotogramas", "Fondo de referencia",
                             "Siluetas"};
    for(int i = 0; i < 6; i++){
        pegar(lienzo, celdas[i], celda3x3(lienzo.size(), i), titulos[i]);
    }
}

void ProcesadorAndroid::procesar(const Mat &rgba, Mat &salidaRgba){
    CV_Assert(!rgba.empty() && rgba.type() == CV_8UC4); // lo que entrega CvCameraViewFrame.rgba()
    auto t0 = Reloj::now();
    cvtColor(rgba, bgr, COLOR_RGBA2BGR); // el núcleo trabaja en BGR, como con VideoCapture en el escritorio

    // Últimos fotogramas para el benchmark (reutiliza la memoria del más antiguo).
    Mat guardado;
    if(recientes.size() == RECIENTES){
        guardado = recientes.front();
        recientes.pop_front();
    }
    bgr.copyTo(guardado);
    recientes.push_back(guardado);

    auto t1 = Reloj::now();
    Reloj::time_point t2 = t1, t3, t4;
    ocl::setUseOpenCL(openCL); // el indicador es de cada hilo, y la cámara entrega los fotogramas en su propio hilo
    tiempos.openCL = false;
    if(modo == MODO_SILUETAS){
        salida = siluetas.procesar(bgr);
        t3 = t4 = Reloj::now();
    }else if(openCL){
        static_cast<ParametrosEco &>(gpu) = cpu; // los mismos parámetros que el pipeline CPU
        bgr.copyTo(uEntrada);                    // RAM -> memoria del dispositivo OpenCL
        ocl::finish();
        t2 = Reloj::now();
        uSalida = gpu.procesar(uEntrada);
        ocl::finish();                           // las funciones con UMat solo encolan kernels: hay que esperarlos
        t3 = Reloj::now();
        uSalida.copyTo(salida);                  // memoria del dispositivo -> RAM
        t4 = Reloj::now();
        tiempos.openCL = ocl::useOpenCL();       // false: no hay dispositivo y la T-API ejecutó todo en la CPU
    }else{
        salida = cpu.procesar(bgr);
        t3 = t4 = Reloj::now();
    }
    CV_Assert(!salida.empty());

    const Mat *mostrada = vista == VISTA_ORIGINAL ? &bgr : &salida;
    if(vista == VISTA_LADO_A_LADO || vista == VISTA_ETAPAS){
        lienzo.create(bgr.size(), CV_8UC3);
        lienzo.setTo(Scalar::all(0));
        Size s = bgr.size();
        if(vista == VISTA_LADO_A_LADO){
            pegar(lienzo, bgr, Rect(0, s.height / 4, s.width / 2, s.height / 2), "Original");
            pegar(lienzo, salida, Rect(s.width / 2, s.height / 4, s.width / 2, s.height / 2),
                  modo == MODO_SILUETAS ? "Siluetas" : "Estelas");
        }else if(modo == MODO_SILUETAS){
            etapasSiluetas(siluetas, bgr, salida, lienzo);
        }else if(openCL){
            etapasEco(gpu, bgr, salida, lienzo);
        }else{
            etapasEco(cpu, bgr, salida, lienzo);
        }
        mostrada = &lienzo;
    }
    cvtColor(*mostrada, salidaRgba, COLOR_BGR2RGBA);
    if(modo == MODO_SILUETAS && siluetas.cuentaCalibracion > 0){ // a media altura: arriba y abajo hay controles encima
        string aviso = format("Calibrando el fondo: salga de la escena (%d)", siluetas.cuentaCalibracion);
        Point lugar(10, salidaRgba.rows / 2);
        putText(salidaRgba, aviso, lugar, FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 0, 255), 5, LINE_AA); // contorno
        putText(salidaRgba, aviso, lugar, FONT_HERSHEY_SIMPLEX, 0.6, Scalar(255, 255, 0, 255), 2, LINE_AA);
    }
    auto t5 = Reloj::now();
    tiempos.entrada = ms(t0, t1);
    tiempos.subida = ms(t1, t2);
    tiempos.nucleo = ms(t2, t3);
    tiempos.bajada = ms(t3, t4);
    tiempos.vista = ms(t4, t5);
    tiempos.total = ms(t0, t5);
}

string benchmarkAndroid(const vector<Mat> &fotogramas, const string &carpeta, int medidos){
    CV_Assert(!fotogramas.empty());
    string dispositivo = describirOpenCL(); // activa OpenCL en este hilo, si hay un dispositivo
    bool hayOpenCL = ocl::useOpenCL();
    string info = getBuildInformation(), paralelo = "?";
    size_t pos = info.find("Parallel framework:");
    if(pos != string::npos){
        paralelo = info.substr(pos + 19, info.find('\n', pos) - pos - 19);
        paralelo.erase(0, paralelo.find_first_not_of(' '));
    }

    // Las filas "defecto" del benchmark del escritorio, con los mismos parámetros, para compararlas directamente.
    struct Config{
        string nombre;
        Size tam;
        double periodoMs;
    };
    const Config configuraciones[] = {{"defecto (k=11, d=9)", Size(640, 480), 0},
                                      {"defecto (k=11, d=9)", Size(1280, 720), 0},
                                      {"defecto a ritmo de camara (30 FPS)", Size(640, 480), 1000.0 / 30}};
    const ParametrosEco p;
    const int perfilados = 20, comparados = 30;

    ofstream csv(carpeta + "/benchmark_android.csv");
    csv << "configuracion,ancho,alto,pipeline,primer_ms,subida_ms,nucleo_ms,nucleo_p95_ms,bajada_ms,total_ms,total_p95_ms,"
           "total_media_ms,fps,nucleos_cpu,ram_mb,dif_max,dif_mae,dif_psnr_db,dif_pct_mayor2\n";
    ostringstream tiempos, equivalencia, perfil;
    tiempos << "| Resolución | Configuración | Pipeline | 1.er fotograma | Subida | Núcleo | Bajada | Total | Total p95 | "
               "FPS | Núcleos CPU | RAM (MB) |\n|---|---|---|---|---|---|---|---|---|---|---|---|\n";
    equivalencia << "| Resolución | Configuración | Máx. dif. | MAE | PSNR (dB) | % valores con dif. > 2 |\n"
                    "|---|---|---|---|---|---|\n";
    perfil << "| Pipeline |";
    for(const char *etapa : ETAPAS){
        perfil << " " << etapa << " |";
    }
    perfil << "\n|---|";
    for(size_t j = 0; j < ETAPAS.size(); j++){
        perfil << "---|";
    }
    perfil << "\n";

    for(const Config &c : configuraciones){
        vector<Mat> escalados;
        for(const Mat &f : fotogramas){
            Mat r;
            resize(f, r, c.tam, 0, 0, INTER_LINEAR);
            escalados.push_back(r);
        }
        bool primera = &c == &configuraciones[0];
        vector<Medicion> m = {medirPipeline(false, escalados, p, medidos, primera ? perfilados : 0, CALENTAMIENTO, c.periodoMs)};
        if(hayOpenCL){
            m.push_back(medirPipeline(true, escalados, p, medidos, primera ? perfilados : 0, CALENTAMIENTO, c.periodoMs));
        }
        // Equivalencia después de medir: así el primer fotograma OpenCL medido incluye la compilación de los kernels.
        Equivalencia e;
        if(hayOpenCL){
            e = compararPipelines(escalados, p, comparados);
            equivalencia << "| " << c.tam.width << "x" << c.tam.height << " | " << c.nombre << " | " << e.maxima << " | "
                         << format("%.4f | %.1f | %.3f", e.mae, e.psnr, e.porcentajeMayor2) << " |\n";
            if(primera){
                Mat diferencia;
                absdiff(e.salidaCPU, e.salidaOpenCL, diferencia);
                imwrite(carpeta + "/salida_cpu.png", e.salidaCPU);
                imwrite(carpeta + "/salida_opencl.png", e.salidaOpenCL);
                imwrite(carpeta + "/diferencia_x50.png", diferencia * 50);
            }
        }
        for(const Medicion &x : m){
            string pipeline = x.openCL ? "OpenCL (UMat)" : "CPU (Mat)";
            tiempos << "| " << c.tam.width << "x" << c.tam.height << " | " << c.nombre << " | " << pipeline << " | "
                    << format("%.1f | %.2f | %.2f | %.2f | %.2f | %.2f | %.1f | %.1f | %.0f", x.primerFotograma,
                              x.subida.mediana, x.nucleo.mediana, x.bajada.mediana, x.total.mediana, x.total.p95, x.fps,
                              x.nucleosCPU, x.ramMB)
                    << " |\n";
            csv << "\"" << c.nombre << "\"," << c.tam.width << "," << c.tam.height << ",\"" << pipeline << "\","
                << x.primerFotograma << "," << x.subida.mediana << "," << x.nucleo.mediana << "," << x.nucleo.p95 << ","
                << x.bajada.mediana << "," << x.total.mediana << "," << x.total.p95 << "," << x.total.media << "," << x.fps
                << "," << x.nucleosCPU << "," << x.ramMB;
            if(x.openCL){
                csv << "," << e.maxima << "," << e.mae << "," << e.psnr << "," << e.porcentajeMayor2 << "\n";
            }else{
                csv << ",,,,\n";
            }
            if(primera){
                perfil << "| " << pipeline << " |";
                for(double v : x.perfil){
                    perfil << format(" %.2f |", v);
                }
                perfil << "\n";
            }
        }
    }

    ostringstream md;
    md << "# Benchmark en Android: CPU (cv::Mat) vs OpenCL (cv::UMat)\n\n"
       << "Generado por la app (botón Benchmark). Todos los valores son mediciones de esta ejecución.\n\n"
       << "- OpenCV " << CV_VERSION << "; CPU con " << getNumThreads() << " hilos (" << paralelo << "); IPP "
       << (ipp::useIPP() ? "activo" : "no disponible") << "\n"
       << "- OpenCL: " << dispositivo << "\n"
       << "- Entrada: los " << fotogramas.size() << " últimos fotogramas de la cámara (" << fotogramas[0].cols << "x"
       << fotogramas[0].rows << "), reescalados a cada resolución; parámetros por defecto, iguales a las filas \"defecto\" "
          "del benchmark del escritorio.\n"
       << "- Por pipeline: calentamiento de max(" << CALENTAMIENTO << " fotogramas, capacidad del búfer, "
       << CALENTAMIENTO_SEGUNDOS << " s) fuera de la medición y " << medidos << " fotogramas medidos.\n"
       << "- Tiempos en ms por fotograma (mediana). OpenCL total = subida + núcleo + bajada, cada parte cerrada con "
          "`cv::ocl::finish()`. FPS = 1000 / media del total.\n"
       << (hayOpenCL ? "" : "- Sin dispositivo OpenCL: solo se mide la CPU.\n")
       << "\n## Tiempos por fotograma\n\n" << tiempos.str();
    if(hayOpenCL){
        md << "\n## Diferencia entre la salida CPU y la OpenCL (" << comparados << " fotogramas, desde el primero)\n\n"
           << equivalencia.str() << "\nImágenes (640x480): salida_cpu.png, salida_opencl.png, diferencia_x50.png.\n";
    }
    md << "\n## Perfil por etapa a 640x480 (ms por fotograma, " << perfilados
       << " fotogramas, `cv::ocl::finish()` al final de cada etapa)\n\n" << perfil.str();
    ofstream(carpeta + "/benchmark_android.md") << md.str();
    return md.str();
}
