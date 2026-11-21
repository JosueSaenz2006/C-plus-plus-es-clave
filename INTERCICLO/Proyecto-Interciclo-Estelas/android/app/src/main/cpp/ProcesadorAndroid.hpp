// ProcesadorAndroid.hpp
// Etapa 4 del integrador: capa nativa de la app Android. Recibe los fotogramas RGBA de la cámara, los procesa con el
// mismo núcleo del escritorio (EcoBoceto; GeneradorEstelas en el modo siluetas) y devuelve la vista pedida en RGBA.
// No depende de JNI ni de Android: native-lib.cpp solo traduce las llamadas de Java, y tests/Pruebas.cpp la prueba en el
// escritorio.
#pragma once

#include "EcoBoceto.hpp"
#include "Utilidades.hpp"

#include <string>

// Posición de cada valor en el int[] que la interfaz envía con cada fotograma (Procesador.java usa los mismos índices).
enum Parametro{
    P_CAPAS, P_SEPARACION, P_PESO, P_EFECTO, P_BOCETO, P_CLAHE, P_MEDIANA, P_BILATERAL, P_MORFOLOGIA, P_KERNEL, P_TRAZO,
    P_COLOR, P_OPENCL, P_VISTA, P_MODO,
    P_FONDO, // contador: cada vez que la interfaz lo incrementa, el modo siluetas vuelve a calibrar el fondo
    P_PESO_DOG, // g x 10: peso del kernel DoG (10 = 1,0)
    N_PARAMETROS
};
enum Vista{ VISTA_ESTELAS, VISTA_ORIGINAL, VISTA_LADO_A_LADO, VISTA_ETAPAS };
enum Modo{ MODO_ECO, MODO_SILUETAS };

// Tiempos del último fotograma en ms. Subida, núcleo y bajada son las partes que mide el escritorio (Etapa 2);
// con la CPU subida = bajada = 0.
struct TiemposNativos{
    double entrada = 0;    // RGBA de la cámara -> BGR del núcleo
    double subida = 0, nucleo = 0, bajada = 0;
    double vista = 0;      // composición de la vista pedida y BGR -> RGBA
    double total = 0;
    bool openCL = false;   // el pipeline UMat corrió con OpenCL activo (false: CPU, o UMat sin dispositivo OpenCL)
};

class ProcesadorAndroid{
    public:
        static constexpr size_t RECIENTES = 30; // fotogramas que se guardan para el benchmark
        static constexpr int ESPERA_FONDO = 90;  // siluetas: ~3 s para salir de la escena, como en el escritorio

        EcoBoceto cpu;              // pipeline CPU (Mat); guarda además los parámetros que llegan de la interfaz
        EcoBocetoOCL gpu;           // pipeline OpenCL (UMat); recibe una copia de esos parámetros en cada fotograma
        GeneradorEstelas siluetas;  // modo siluetas del interciclo (solo CPU)
        bool openCL = false;
        int vista = VISTA_ESTELAS, modo = MODO_ECO;
        TiemposNativos tiempos;     // del último fotograma
        deque<Mat> recientes;       // últimos fotogramas BGR (entrada del benchmark)

        vector<int> parametros() const;
        void fijarParametros(const vector<int> &p);      // cv::Exception si no son N_PARAMETROS valores
        void procesar(const Mat &rgba, Mat &salidaRgba); // RGBA 8 bits -> vista RGBA del mismo tamaño

    private:
        Mat bgr, salida, lienzo;
        UMat uEntrada, uSalida;
        int fondo = 0; // último valor recibido de P_FONDO
};

// Benchmark en el teléfono con las mismas funciones del escritorio (medirPipeline, compararPipelines), con los
// parámetros por defecto: CPU y, si hay un dispositivo OpenCL, OpenCL. Escribe benchmark_android.md, .csv y las salidas
// de la comparación en carpeta, y devuelve el Markdown.
string benchmarkAndroid(const vector<Mat> &fotogramas, const string &carpeta, int medidos);
