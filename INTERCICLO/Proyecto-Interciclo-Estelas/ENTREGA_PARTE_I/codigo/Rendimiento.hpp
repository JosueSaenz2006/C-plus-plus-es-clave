// Rendimiento.hpp
// Etapa 2 del integrador: medición del pipeline dual (CPU con cv::Mat, GPU con cv::UMat y OpenCL).
//   - Tiempos con std::chrono. Una función con UMat solo encola kernels OpenCL y vuelve enseguida: antes de leer el
//     reloj se espera a la GPU con cv::ocl::finish(); si no, se mediría el tiempo de encolar, no el de procesar.
//   - Por fotograma: subida RAM -> VRAM, núcleo (procesar), bajada VRAM -> RAM y total.
//   - Memoria: RAM del proceso (/proc/self/status) y memoria del proceso en la GPU (nvidia-smi).
#pragma once

#include "EcoBoceto.hpp"

#include <string>

const int CALENTAMIENTO = 30;            // fotogramas que no se miden (además se llena el búfer del eco)...
const double CALENTAMIENTO_SEGUNDOS = 1; // ...y al menos 1 s de carga continua: la GPU sube su frecuencia con la carga

struct Estadistica{
    double mediana = 0, p95 = 0, media = 0; // ms
};
Estadistica estadistica(vector<double> valores);

struct Medicion{
    bool openCL = false;           // false: CPU (Mat); true: T-API (UMat)
    double primerFotograma = 0;    // ms del primer fotograma: compilación JIT de los kernels OpenCL y reservas de memoria
    Estadistica subida, nucleo, bajada, total; // ms por fotograma, sin el calentamiento (en CPU subida = bajada = 0)
    double fps = 0;                // fotogramas medidos / suma de sus tiempos totales
    double nucleosCPU = 0;         // tiempo de CPU del proceso / tiempo real: núcleos ocupados en promedio
    double ramMB = 0, vramMB = -1; // al terminar: RAM del proceso y su memoria en la GPU (-1 = no se pudo medir)
    array<double, ETAPAS.size()> perfil{}; // ms promedio por etapa (pasada aparte, con ocl::finish en cada etapa)
    string estadoGPU;      // P-state, reloj y PCIe al terminar de medir (solo OpenCL)
};

// Mide un pipeline con los fotogramas (ya en RAM) y los parámetros dados: los dos pipelines reciben exactamente lo mismo.
// periodoMs > 0 imita a una cámara: cada fotograma empieza un período después del anterior (33,3 ms = 30 FPS).
Medicion medirPipeline(bool openCL, const vector<Mat> &fotogramas, const ParametrosEco &p, int medidos, int perfilados = 0,
                       int calentamiento = CALENTAMIENTO, double periodoMs = 0);

// Diferencias entre la salida CPU y la OpenCL procesando la misma secuencia desde el primer fotograma.
struct Equivalencia{
    double maxima = 0, mae = 0, psnr = 0;  // salida final, sobre todos los valores (píxel x canal) comparados
    double porcentajeMayor2 = 0;           // % de valores con |diferencia| > 2 niveles
    array<double, 8> etapas{};             // máxima diferencia por etapa en el último fotograma (gris .. salida)
    Mat salidaCPU, salidaOpenCL;           // salidas del último fotograma (evidencia)
};
const array<const char *, 8> ETAPAS_COMPARADAS = {"gris", "CLAHE", "mediana", "bilateral", "DoG", "trazo", "boceto",
                                                  "salida"};
Equivalencia compararPipelines(const vector<Mat> &fotogramas, const ParametrosEco &p, int comparados);

struct EstadoGPU{
    double uso = -1;       // % de uso de toda la GPU (-1 = nvidia-smi no disponible)
    double memoriaMB = -1; // memoria de este proceso en la GPU (contextos OpenCL y OpenGL)
    string estado;         // estado de energía (P0 = máximo rendimiento), reloj SM y generación del enlace PCIe
};
EstadoGPU consultarGPU();                          // llama a nvidia-smi (~50 ms): no usar en cada fotograma
double memoriaRAMMB(const string &campo = "VmRSS:"); // VmRSS (actual) o VmHWM (pico) de /proc/self/status
string describirOpenCL();                          // activa OpenCL y describe el dispositivo, o dice por qué no hay

// Barrido de configuraciones (resoluciones, tamaño del kernel DoG, bilateral...) -> CSV y Markdown en carpeta.
int ejecutarBenchmark(const vector<Mat> &fotogramas, const string &origen, const string &carpeta, int medidos);
