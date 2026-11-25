// Rendimiento.cpp
// Medición del pipeline dual (CPU / OpenCL) y benchmark reproducible de la Etapa 2.

#include "Rendimiento.hpp"

#include <algorithm>   // sort
#include <chrono>      // steady_clock: reloj monótono para medir; system_clock: hora del registro
#include <cmath>       // ceil, log10
#include <cstdio>      // popen
#include <ctime>       // clock: tiempo de CPU del proceso, sumando todos sus hilos
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>      // infinito (PSNR de imágenes idénticas)
#include <numeric>     // accumulate
#include <sstream>
#include <thread>      // sleep_until: ritmo de cámara
#include <type_traits> // is_same_v
#include <unistd.h>    // getpid

#include <opencv2/core/ocl.hpp>

using Reloj = chrono::steady_clock;

const int PERFILADOS = 20; // fotogramas de la pasada del perfil por etapa
const int COMPARADOS = 30; // fotogramas de la comparación CPU / OpenCL

static double ms(Reloj::time_point a, Reloj::time_point b){
    return chrono::duration<double, milli>(b - a).count();
}

static string texto(double valor, int decimales = 2){
    if(valor < 0){
        return "-"; // no medido
    }
    if(std::isinf(valor)){
        return "inf";
    }
    ostringstream t;
    t << fixed << setprecision(decimales) << valor;
    return t.str();
}

static string horaActual(){ // para cruzar el registro con el monitor de nvidia-smi
    auto ahora = chrono::system_clock::now();
    time_t segundos = chrono::system_clock::to_time_t(ahora);
    int milisegundos = (int)(chrono::duration_cast<chrono::milliseconds>(ahora.time_since_epoch()).count() % 1000);
    char hora[16];
    strftime(hora, sizeof(hora), "%H:%M:%S", localtime(&segundos));
    return format("%s.%03d", hora, milisegundos);
}

Estadistica estadistica(vector<double> valores){
    Estadistica e;
    if(valores.empty()){
        return e;
    }
    sort(valores.begin(), valores.end());
    size_t n = valores.size();
    e.mediana = n % 2 ? valores[n / 2] : (valores[n / 2 - 1] + valores[n / 2]) / 2;
    e.p95 = valores[(size_t)ceil(0.95 * n) - 1]; // percentil 95 por rango más cercano
    e.media = accumulate(valores.begin(), valores.end(), 0.0) / n;
    return e;
}

// M = Mat (CPU) o UMat (OpenCL). El mismo bucle mide los dos; solo el pipeline OpenCL sube y baja la imagen.
template<class M>
static Medicion medir(const vector<Mat> &fotogramas, const ParametrosEco &p, int medidos, int perfilados, int calentamiento,
                      double periodoMs){
    constexpr bool gpu = is_same_v<M, UMat>;
    EcoBocetoT<M> eco;
    static_cast<ParametrosEco &>(eco) = p;
    M entrada, resultado;
    Mat salida;

    // Un fotograma: {subida, núcleo, bajada} en ms. Con periodoMs, antes espera a que "llegue" el fotograma.
    Reloj::time_point llegada = Reloj::now();
    auto procesarUno = [&](const Mat &fotograma){
        if(periodoMs > 0){
            this_thread::sleep_until(llegada);
            llegada += chrono::microseconds((long long)(periodoMs * 1000));
        }
        auto t0 = Reloj::now();
        if constexpr(gpu){
            fotograma.copyTo(entrada); // RAM -> VRAM
            ocl::finish();
        }else{
            entrada = fotograma;       // la CPU procesa el fotograma donde ya está: en la RAM
        }
        auto t1 = Reloj::now();
        resultado = eco.procesar(entrada);
        if constexpr(gpu){
            ocl::finish();             // espera a que terminen los kernels que encoló procesar()
        }
        auto t2 = Reloj::now();
        if constexpr(gpu){
            resultado.copyTo(salida);  // VRAM -> RAM (lectura bloqueante)
        }else{
            salida = resultado;
        }
        auto t3 = Reloj::now();
        return array<double, 3>{ms(t0, t1), ms(t1, t2), ms(t2, t3)};
    };

    Medicion m;
    m.openCL = gpu;
    // Calentamiento: el primer fotograma compila los kernels OpenCL (JIT) y reserva memoria; el búfer del eco debe
    // estar lleno, para medir siempre la suma de las N capas; y la GPU necesita carga continua para subir su frecuencia.
    calentamiento = max(calentamiento, eco.capacidadBuffer());
    auto inicioCalentamiento = Reloj::now();
    int calentados = 0;
    for(; calentados < calentamiento || ms(inicioCalentamiento, Reloj::now()) < CALENTAMIENTO_SEGUNDOS * 1000 ||
          calentados % fotogramas.size() != 0; calentados++){
        auto t = procesarUno(fotogramas[calentados % fotogramas.size()]);
        if(calentados == 0){
            m.primerFotograma = t[0] + t[1] + t[2];
        }
    }
    calentamiento = calentados;

    medidos = max(medidos, 1);
    vector<double> subida, nucleo, bajada, total;
    clock_t cpuInicio = clock();
    auto inicio = Reloj::now();
    for(int i = calentamiento; i < calentamiento + medidos; i++){
        auto t = procesarUno(fotogramas[i % fotogramas.size()]);
        subida.push_back(t[0]);
        nucleo.push_back(t[1]);
        bajada.push_back(t[2]);
        total.push_back(t[0] + t[1] + t[2]);
    }
    double real = ms(inicio, Reloj::now()) / 1000.0;
    m.nucleosCPU = (double)(clock() - cpuInicio) / CLOCKS_PER_SEC / real;
    periodoMs = 0; // el perfil se mide sin pausas
    m.subida = estadistica(subida);
    m.nucleo = estadistica(nucleo);
    m.bajada = estadistica(bajada);
    m.total = estadistica(total);
    m.fps = 1000.0 / m.total.media;
    m.ramMB = memoriaRAMMB();
    if(gpu){
        EstadoGPU estado = consultarGPU();
        m.vramMB = estado.memoriaMB;
        m.estadoGPU = estado.estado;
    }

    // Perfil por etapa en una pasada aparte: esperar a la GPU en cada etapa le quita paralelismo.
    if(perfilados > 0){
        eco.perfilar = true;
        for(int i = 0; i < perfilados; i++){
            procesarUno(fotogramas[(calentamiento + medidos + i) % fotogramas.size()]);
        }
        for(size_t j = 0; j < m.perfil.size(); j++){
            m.perfil[j] = eco.perfil[j] / perfilados;
        }
    }
    return m;
}

Medicion medirPipeline(bool openCL, const vector<Mat> &fotogramas, const ParametrosEco &p, int medidos, int perfilados,
                       int calentamiento, double periodoMs){
    CV_Assert(!fotogramas.empty());
    return openCL ? medir<UMat>(fotogramas, p, medidos, perfilados, calentamiento, periodoMs)
                  : medir<Mat>(fotogramas, p, medidos, perfilados, calentamiento, periodoMs);
}

Equivalencia compararPipelines(const vector<Mat> &fotogramas, const ParametrosEco &p, int comparados){
    CV_Assert(!fotogramas.empty());
    EcoBoceto cpu;
    EcoBocetoOCL gpu;
    static_cast<ParametrosEco &>(cpu) = p;
    static_cast<ParametrosEco &>(gpu) = p;
    Equivalencia e;
    double sumaAbs = 0, sumaCuadrados = 0, mayores2 = 0, valores = 0;
    UMat entrada;
    Mat a, b, dif, dif64;
    for(int i = 0; i < comparados; i++){
        const Mat &f = fotogramas[i % fotogramas.size()];
        f.copyTo(entrada);
        a = cpu.procesar(f);
        gpu.procesar(entrada).copyTo(b);
        absdiff(a, b, dif);
        dif = dif.reshape(1); // un canal: cada valor es un píxel x canal
        double maximo = 0;
        minMaxLoc(dif, nullptr, &maximo);
        e.maxima = max(e.maxima, maximo);
        sumaAbs += sum(dif)[0];
        dif.convertTo(dif64, CV_64F);
        sumaCuadrados += dif64.dot(dif64);
        mayores2 += countNonZero(dif > 2);
        valores += (double)dif.total();
    }
    e.mae = sumaAbs / valores;
    double mse = sumaCuadrados / valores;
    e.psnr = mse == 0 ? numeric_limits<double>::infinity() : 10 * log10(255.0 * 255.0 / mse);
    e.porcentajeMayor2 = 100 * mayores2 / valores;

    // Etapa por etapa (último fotograma): indica en qué filtro aparece cada diferencia.
    auto maxDif = [](const Mat &x, const UMat &y){
        if(x.empty() || x.size() != y.size() || x.type() != y.type()){
            return -1.0; // etapa no ejecutada (por ejemplo, sin boceto)
        }
        Mat yRam;
        y.copyTo(yRam);
        return norm(x, yRam, NORM_INF);
    };
    e.etapas = {maxDif(cpu.gris, gpu.gris), maxDif(cpu.ecualizada, gpu.ecualizada),
                maxDif(cpu.sinImpulsos, gpu.sinImpulsos), maxDif(cpu.suavizada, gpu.suavizada),
                maxDif(cpu.respuesta, gpu.respuesta), maxDif(cpu.trazos, gpu.trazos),
                maxDif(cpu.bocetoActual, gpu.bocetoActual), norm(a, b, NORM_INF)};
    e.salidaCPU = a;
    e.salidaOpenCL = b;
    return e;
}

EstadoGPU consultarGPU(){
    EstadoGPU e;
    // Uso de toda la GPU y memoria por proceso (NVIDIA). Con otra GPU o sin nvidia-smi no imprime nada. La memoria sale
    // de "pmon", que incluye los contextos de cómputo (OpenCL) y de gráficos (OpenGL de la vista 3D); la consulta de
    // procesos de cómputo no ve los de gráficos.
    FILE *tubo = popen("nvidia-smi --query-gpu=utilization.gpu,pstate,clocks.sm,pcie.link.gen.gpucurrent "
                       "--format=csv,noheader,nounits 2>/dev/null; nvidia-smi pmon -c 1 -s m 2>/dev/null", "r");
    if(!tubo){
        return e;
    }
    char linea[256];
    while(fgets(linea, sizeof(linea), tubo)){
        int gpu = 0, pid = 0, pstate = 0, pcie = 0;
        double mb = 0, uso = 0, reloj = 0;
        char tipo[8];
        if(e.uso < 0 && sscanf(linea, "%lf, P%d, %lf, %d", &uso, &pstate, &reloj, &pcie) == 4){ // línea de la GPU
            e.uso = uso;
            e.estado = format("P%d %.0f MHz PCIe gen%d", pstate, reloj, pcie);
        }else if(linea[0] != '#' && sscanf(linea, "%d %d %7s %lf", &gpu, &pid, tipo, &mb) == 4 && pid == getpid()){
            e.memoriaMB = max(e.memoriaMB, 0.0) + mb; // "gpu pid tipo(C/G/C+G) MB ..." de pmon
        }
    }
    pclose(tubo);
    if(e.uso >= 0 && e.memoriaMB < 0){
        e.memoriaMB = 0; // nvidia-smi responde y este proceso no aparece: no tiene memoria en la GPU
    }
    return e;
}

double memoriaRAMMB(const string &campo){
    ifstream estado("/proc/self/status"); // líneas "VmRSS:   123456 kB"
    string clave;
    while(estado >> clave){
        if(clave == campo){
            double kB = 0;
            estado >> kB;
            return kB / 1024.0;
        }
    }
    return -1;
}

string describirOpenCL(){
    if(!ocl::haveOpenCL()){
        return "no disponible (OpenCV no encontró el runtime OpenCL)";
    }
    ocl::setUseOpenCL(true);
    if(!ocl::useOpenCL()){
        return "no disponible (no hay un dispositivo OpenCL utilizable, o se desactivó con OPENCV_OPENCL_DEVICE=disabled)";
    }
    const ocl::Device &d = ocl::Device::getDefault();
    return d.name() + " | " + d.version() + " | driver " + d.driverVersion() + " | " + to_string(d.maxComputeUnits()) +
           " unidades de cómputo | " + to_string(d.globalMemSize() >> 20) + " MB";
}

// ---------- Benchmark reproducible: ./vision.bin <video> --benchmark <carpeta> ----------

struct ConfigBenchmark{
    string nombre;
    Size tam;
    int kernel, bilateral, mediana;
    bool boceto;
    double periodoMs = 0; // 0 = fotogramas seguidos (rendimiento sostenido); 33,3 = ritmo de una cámara de 30 FPS
};

static vector<ConfigBenchmark> configuraciones(){
    vector<ConfigBenchmark> c;
    for(Size tam : {Size(640, 480), Size(1280, 720)}){
        c.push_back({"defecto (k=11, d=9)", tam, 11, 9, 5, true});
        for(int k : {5, 21, 31}){
            c.push_back({"k=" + to_string(k), tam, k, 9, 5, true});
        }
        for(int d : {5, 15, 25}){
            c.push_back({"d=" + to_string(d), tam, 11, d, 5, true});
        }
        c.push_back({"carga maxima (k=31, d=25)", tam, 31, 25, 5, true});
        c.push_back({"mediana 7 (sin version OpenCL)", tam, 11, 9, 7, true});
        c.push_back({"solo eco (sin boceto)", tam, 11, 9, 5, false});
        c.push_back({"defecto a ritmo de camara (30 FPS)", tam, 11, 9, 5, true, 1000.0 / 30});
    }
    c.push_back({"defecto (k=11, d=9)", Size(1920, 1080), 11, 9, 5, true});
    return c;
}

int ejecutarBenchmark(const vector<Mat> &fotogramas, const string &origen, const string &carpeta, int medidos){
    if(fotogramas.empty()){
        cerr << "ERROR: no hay fotogramas para el benchmark" << endl;
        return 1;
    }
    filesystem::create_directories(carpeta);

    // Costo de activar OpenCL: carga del runtime, contexto y cola de comandos.
    double ramAntes = memoriaRAMMB();
    auto t0 = Reloj::now();
    string dispositivo = describirOpenCL();
    bool hayOpenCL = ocl::useOpenCL();
    if(hayOpenCL){
        UMat prueba(16, 16, CV_8UC1, Scalar(1));
        prueba.setTo(Scalar(2)); // primer kernel: obliga a crear el contexto y la cola
        ocl::finish();
    }
    double msActivar = ms(t0, Reloj::now());
    double ramDespues = memoriaRAMMB();
    EstadoGPU gpuInicial = consultarGPU();

    string info = getBuildInformation(), paralelo = "?";
    size_t pos = info.find("Parallel framework:");
    if(pos != string::npos){
        paralelo = info.substr(pos + 19, info.find('\n', pos) - pos - 19);
        paralelo.erase(0, paralelo.find_first_not_of(' '));
    }

    cout << "Benchmark CPU (Mat) vs OpenCL (UMat)" << endl
         << "  OpenCV " << CV_VERSION << ", " << getNumThreads() << " hilos (" << paralelo << ")" << endl
         << "  OpenCL: " << dispositivo << endl
         << "  " << fotogramas.size() << " fotogramas en RAM; calentamiento max(" << CALENTAMIENTO << " fotogramas, búfer, "
         << CALENTAMIENTO_SEGUNDOS << " s); " << medidos << " medidos por pipeline" << endl;
    if(!hayOpenCL){
        cout << "  AVISO: sin OpenCL solo se mide la CPU." << endl;
    }

    // Tres pipelines: CPU con OpenCV por defecto (usa IPP de Intel si está compilado), CPU sin IPP y OpenCL.
    // Se mide la CPU sin IPP porque el bilateral de IPP decide sus hilos por el tamaño de la imagen y aquí usa solo uno:
    // el speedup se calcula contra la CPU más rápida, para no inflarlo.
    bool ippInicial = ipp::useIPP();
    struct Variante{
        string nombre;
        bool openCL, ipp;
    };
    vector<Variante> variantes = {{"CPU (Mat, IPP)", false, true}, {"CPU (Mat, sin IPP)", false, false}};
    if(hayOpenCL){
        variantes.push_back({"OpenCL (UMat)", true, ippInicial});
    }

    ofstream csv(carpeta + "/benchmark.csv"), csvPerfil(carpeta + "/perfil_etapas.csv");
    csv << "configuracion,ancho,alto,kernel,bilateral,mediana,boceto,pipeline,hora_inicio,hora_fin,primer_ms,subida_ms,"
           "nucleo_ms,nucleo_p95_ms,bajada_ms,total_ms,total_p95_ms,total_media_ms,fps,nucleos_cpu,ram_mb,vram_mb,estado_gpu,"
           "dif_opencl_max,dif_opencl_mae,dif_opencl_psnr_db,dif_opencl_pct_mayor2\n";
    csvPerfil << "configuracion,ancho,alto,pipeline";
    for(const char *etapa : ETAPAS){
        csvPerfil << "," << etapa << "_ms";
    }
    csvPerfil << "\n";

    ostringstream tablaTiempos, tablaEquivalencia, tablaPerfil;
    tablaTiempos << "| Resolución | Configuración | CPU con IPP | CPU sin IPP | OpenCL subida | OpenCL núcleo | OpenCL bajada |"
                    " OpenCL total | FPS mejor CPU | FPS OpenCL | S núcleo | S total | S total vs CPU por defecto |"
                    " 1.er fotograma OpenCL | Núcleos CPU ocupados (IPP / sin IPP / OpenCL) | GPU al medir |\n"
                    "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|\n";
    tablaEquivalencia << "| Resolución | Configuración | Comparado con | Máx. dif. | MAE | PSNR (dB) | % valores con dif. > 2 |"
                         " Máx. dif. por etapa: gris / CLAHE / mediana / bilateral / DoG / trazo / boceto / salida |\n"
                         "|---|---|---|---|---|---|---|---|\n";
    tablaPerfil << "| Resolución | Configuración | Pipeline |";
    for(const char *etapa : ETAPAS){
        tablaPerfil << " " << etapa << " |";
    }
    tablaPerfil << " suma |\n|---|---|---|";
    for(size_t j = 0; j <= ETAPAS.size(); j++){
        tablaPerfil << "---|";
    }
    tablaPerfil << "\n";

    for(const ConfigBenchmark &c : configuraciones()){
        vector<Mat> escalados;
        for(const Mat &f : fotogramas){
            Mat r;
            resize(f, r, c.tam, 0, 0, INTER_LINEAR);
            escalados.push_back(r);
        }
        ParametrosEco p;
        p.kernelPropio = c.kernel;
        p.bilateral = c.bilateral;
        p.mediana = c.mediana;
        p.boceto = c.boceto;
        string resolucion = to_string(c.tam.width) + "x" + to_string(c.tam.height);

        vector<Medicion> m;
        vector<pair<string, string>> horas;
        for(const Variante &v : variantes){
            ipp::setUseIPP(v.ipp);
            string inicio = horaActual();
            m.push_back(medirPipeline(v.openCL, escalados, p, medidos, PERFILADOS, CALENTAMIENTO, c.periodoMs));
            horas.push_back({inicio, horaActual()});
        }
        // La equivalencia va después de medir: así el primer fotograma OpenCL medido incluye la compilación JIT de los
        // kernels nuevos de esta configuración (si se comparara antes, la compilación quedaría fuera del cronómetro).
        vector<Equivalencia> eq; // diferencia de cada CPU con OpenCL
        for(const Variante &v : variantes){
            if(!v.openCL && hayOpenCL){
                ipp::setUseIPP(v.ipp);
                eq.push_back(compararPipelines(escalados, p, COMPARADOS));
            }
        }
        ipp::setUseIPP(ippInicial);

        for(size_t i = 0; i < m.size(); i++){
            csv << "\"" << c.nombre << "\"," << c.tam.width << "," << c.tam.height << "," << c.kernel << "," << c.bilateral
                << "," << c.mediana << "," << c.boceto << ",\"" << variantes[i].nombre << "\"," << horas[i].first << ","
                << horas[i].second << "," << m[i].primerFotograma << "," << m[i].subida.mediana << "," << m[i].nucleo.mediana
                << "," << m[i].nucleo.p95 << "," << m[i].bajada.mediana << "," << m[i].total.mediana << "," << m[i].total.p95
                << "," << m[i].total.media << "," << m[i].fps << "," << m[i].nucleosCPU << "," << m[i].ramMB << ","
                << m[i].vramMB << "," << m[i].estadoGPU;
            if(i < eq.size()){
                csv << "," << eq[i].maxima << "," << eq[i].mae << "," << eq[i].psnr << "," << eq[i].porcentajeMayor2 << "\n";
                tablaEquivalencia << "| " << resolucion << " | " << c.nombre << " | " << variantes[i].nombre << " | "
                                  << eq[i].maxima << " | " << texto(eq[i].mae, 4) << " | " << texto(eq[i].psnr, 1) << " | "
                                  << texto(eq[i].porcentajeMayor2, 3) << " |";
                for(size_t j = 0; j < eq[i].etapas.size(); j++){
                    tablaEquivalencia << (j ? " / " : " ") << texto(eq[i].etapas[j], j == 4 ? 4 : 0);
                }
                tablaEquivalencia << " |\n";
            }else{
                csv << ",,,,\n";
            }
            csvPerfil << "\"" << c.nombre << "\"," << c.tam.width << "," << c.tam.height << ",\"" << variantes[i].nombre << "\"";
            double suma = 0;
            for(double v : m[i].perfil){
                csvPerfil << "," << v;
                suma += v;
            }
            csvPerfil << "\n";
            if((c.nombre.rfind("defecto", 0) == 0 && c.periodoMs == 0) || c.nombre.rfind("mediana", 0) == 0 ||
               c.nombre.rfind("carga", 0) == 0){
                tablaPerfil << "| " << resolucion << " | " << c.nombre << " | " << variantes[i].nombre << " |";
                for(double v : m[i].perfil){
                    tablaPerfil << " " << texto(v) << " |";
                }
                tablaPerfil << " " << texto(suma) << " |\n";
            }
        }

        const Medicion &cpuIPP = m[0], &cpuSinIPP = m[1];
        double mejorCPU = min(cpuIPP.total.mediana, cpuSinIPP.total.mediana);
        cout << "[" << horaActual() << "] " << resolucion << " " << c.nombre << ": CPU " << texto(cpuIPP.total.mediana)
             << " ms (IPP) / " << texto(cpuSinIPP.total.mediana) << " ms (sin IPP)";
        tablaTiempos << "| " << resolucion << " | " << c.nombre << " | " << texto(cpuIPP.total.mediana) << " | "
                     << texto(cpuSinIPP.total.mediana) << " |";
        if(m.size() == 3){
            const Medicion &g = m[2];
            cout << " | OpenCL " << texto(g.subida.mediana) << " + " << texto(g.nucleo.mediana) << " + "
                 << texto(g.bajada.mediana) << " = " << texto(g.total.mediana) << " ms (" << g.estadoGPU << ") | S total "
                 << texto(mejorCPU / g.total.mediana, 1) << "x | dif. máx " << eq[0].maxima << " / " << eq[1].maxima << endl;
            tablaTiempos << " " << texto(g.subida.mediana) << " | " << texto(g.nucleo.mediana) << " | "
                         << texto(g.bajada.mediana) << " | " << texto(g.total.mediana) << " | "
                         << texto(max(cpuIPP.fps, cpuSinIPP.fps), 1) << " | " << texto(g.fps, 1) << " | "
                         << texto(mejorCPU / g.nucleo.mediana, 1) << "x | " << texto(mejorCPU / g.total.mediana, 1) << "x | "
                         << texto(cpuIPP.total.mediana / g.total.mediana, 1) << "x | " << texto(g.primerFotograma, 1)
                         << " ms | " << texto(cpuIPP.nucleosCPU, 1) << " / " << texto(cpuSinIPP.nucleosCPU, 1) << " / "
                         << texto(g.nucleosCPU, 1) << " | " << g.estadoGPU << " |\n";
        }else{
            cout << endl;
            tablaTiempos << " - | - | - | - | " << texto(max(cpuIPP.fps, cpuSinIPP.fps), 1) << " | - | - | - | - | - | "
                         << texto(cpuIPP.nucleosCPU, 1) << " / " << texto(cpuSinIPP.nucleosCPU, 1) << " / - | - |\n";
        }
    }

    ofstream md(carpeta + "/benchmark.md");
    md << "# Benchmark del pipeline dual: CPU (cv::Mat) vs OpenCL (cv::UMat)\n\n"
       << "Generado por `vision.bin --benchmark`. Todos los valores son mediciones de esta ejecución.\n\n"
       << "- OpenCV " << CV_VERSION << "; CPU con " << getNumThreads() << " hilos (" << paralelo << ")\n"
       << "- OpenCL: " << dispositivo << "\n"
       << "- Activar OpenCL (runtime, contexto, cola): " << texto(msActivar, 1) << " ms; RAM del proceso "
       << texto(ramAntes, 1) << " -> " << texto(ramDespues, 1) << " MB; VRAM del proceso " << texto(gpuInicial.memoriaMB, 0)
       << " MB\n"
       << "- Entrada: `" << origen << "`. Fotogramas: " << fotogramas.size() << " distintos, cargados en RAM antes de medir ("
       << fotogramas[0].cols << "x" << fotogramas[0].rows << ", reescalados a cada resolución). Los tres pipelines "
          "reciben los mismos fotogramas y parámetros.\n"
       << "- Por configuración y pipeline: calentamiento de max(" << CALENTAMIENTO << " fotogramas, capacidad del búfer, "
       << CALENTAMIENTO_SEGUNDOS << " s), " << medidos << " fotogramas medidos, " << PERFILADOS << " para el perfil y "
       << COMPARADOS << " para la equivalencia.\n"
       << "- Tiempos en ms por fotograma (mediana). CPU total = procesar(). OpenCL total = subida + núcleo + bajada, "
          "cada parte cerrada con `cv::ocl::finish()`.\n"
       << "- S núcleo = T_CPU / T_núcleo,OpenCL y S total = T_CPU / (T_subida + T_núcleo + T_bajada), con T_CPU = la "
          "CPU más rápida de las dos (con o sin IPP). FPS = 1000 / media del tiempo total.\n"
       << "- GPU al medir: estado de energía, reloj SM y generación PCIe según nvidia-smi al terminar cada medición.\n"
       << "- \"A ritmo de cámara\": cada fotograma empieza 33,3 ms después del anterior, como en la aplicación con una "
          "cámara de 30 FPS; entre fotogramas la CPU y la GPU quedan ociosas. Las demás filas procesan fotogramas seguidos.\n\n"
       << "## Tiempos por fotograma y speedup\n\n" << tablaTiempos.str()
       << "\n## Diferencia entre la salida de cada CPU y la de OpenCL (mismos " << COMPARADOS
       << " fotogramas, desde el primero)\n\n" << tablaEquivalencia.str()
       << "\n## Perfil por etapa (ms por fotograma, con `cv::ocl::finish()` al final de cada etapa)\n\n"
       << tablaPerfil.str();
    cout << "Resultados: " << carpeta << "/benchmark.md, benchmark.csv, perfil_etapas.csv" << endl;
    return 0;
}
