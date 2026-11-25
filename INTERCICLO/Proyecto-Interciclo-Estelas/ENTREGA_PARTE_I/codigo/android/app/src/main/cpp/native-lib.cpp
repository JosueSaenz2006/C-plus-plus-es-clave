// native-lib.cpp
// Puente JNI de la Etapa 4 (mismo esquema del tutorial: los fotogramas llegan como direcciones de cv::Mat obtenidas con
// Mat.getNativeObjAddr()). Solo traduce: el algoritmo está en EcoBoceto.cpp y la adaptación en ProcesadorAndroid.cpp.
// Cualquier excepción de C++ vuelve a Java como excepción, que la app muestra, en lugar de cerrar el proceso.
#include "ProcesadorAndroid.hpp"
#include "Rendimiento.hpp"

#include <android/log.h>
#include <jni.h>

#include <iomanip>
#include <memory>    // unique_ptr
#include <sstream>
#include <stdexcept>

#include <opencv2/core/ocl.hpp>

#define REGISTRAR(...) __android_log_print(ANDROID_LOG_INFO, "Estelas", __VA_ARGS__)

// Error de validación que debe llegar a Java con una clase de excepción concreta.
struct ErrorJava : runtime_error{
    const char *clase;
    ErrorJava(const char *c, const string &mensaje) : runtime_error(mensaje), clase(c){}
};

template<class R, class F>
static R protegido(JNIEnv *env, R porDefecto, F f){
    const char *clase = "java/lang/RuntimeException";
    string mensaje;
    try{
        return f();
    }catch(const ErrorJava &e){
        clase = e.clase;
        mensaje = e.what();
    }catch(const cv::Exception &e){
        mensaje = "OpenCV: " + e.msg;
    }catch(const exception &e){
        mensaje = e.what();
    }
    REGISTRAR("Error en la capa nativa: %s", mensaje.c_str());
    env->ThrowNew(env->FindClass(clase), mensaje.c_str());
    return porDefecto;
}

static ProcesadorAndroid &procesador(jlong h){
    if(h == 0){
        throw ErrorJava("java/lang/IllegalStateException", "el procesador nativo ya fue liberado");
    }
    return *reinterpret_cast<ProcesadorAndroid *>(h);
}

static Mat &mat(jlong direccion){
    if(direccion == 0){
        throw ErrorJava("java/lang/IllegalArgumentException", "dirección de Mat nula");
    }
    return *reinterpret_cast<Mat *>(direccion);
}

extern "C" {

JNIEXPORT jlong JNICALL Java_ups_giiata_estelas_Procesador_crear(JNIEnv *env, jclass){
    return protegido<jlong>(env, 0, []{ return reinterpret_cast<jlong>(new ProcesadorAndroid()); });
}

JNIEXPORT void JNICALL Java_ups_giiata_estelas_Procesador_liberar(JNIEnv *, jclass, jlong h){
    delete reinterpret_cast<ProcesadorAndroid *>(h); // delete de un puntero nulo no hace nada
}

JNIEXPORT jintArray JNICALL Java_ups_giiata_estelas_Procesador_parametros(JNIEnv *env, jclass, jlong h){
    return protegido<jintArray>(env, nullptr, [&]{
        vector<int> p = procesador(h).parametros();
        jintArray a = env->NewIntArray((jsize)p.size());
        env->SetIntArrayRegion(a, 0, (jsize)p.size(), p.data());
        return a;
    });
}

// Procesa un fotograma con los parámetros actuales de la interfaz. Devuelve los tiempos nativos:
// {entrada, subida, núcleo, bajada, vista, total, OpenCL activo (1/0)}.
JNIEXPORT jdoubleArray JNICALL Java_ups_giiata_estelas_Procesador_procesar(JNIEnv *env, jclass, jlong h, jlong rgba,
                                                                          jlong salida, jintArray parametros){
    return protegido<jdoubleArray>(env, nullptr, [&]{
        ProcesadorAndroid &p = procesador(h);
        if(parametros == nullptr || env->GetArrayLength(parametros) != N_PARAMETROS){
            throw ErrorJava("java/lang/IllegalArgumentException", format("se esperaban %d parámetros", (int)N_PARAMETROS));
        }
        vector<int> v(N_PARAMETROS);
        env->GetIntArrayRegion(parametros, 0, N_PARAMETROS, v.data());
        p.fijarParametros(v);
        p.procesar(mat(rgba), mat(salida));
        const TiemposNativos &t = p.tiempos;
        const double r[] = {t.entrada, t.subida, t.nucleo, t.bajada, t.vista, t.total, t.openCL ? 1.0 : 0.0};
        jdoubleArray a = env->NewDoubleArray(7);
        env->SetDoubleArrayRegion(a, 0, 7, r);
        return a;
    });
}

// Como en el tutorial: se activa OpenCL y se registra en logcat si quedó activo, con el dispositivo realmente usado.
JNIEXPORT jstring JNICALL Java_ups_giiata_estelas_Procesador_describirOpenCL(JNIEnv *env, jclass){
    return protegido<jstring>(env, nullptr, [&]{
        string d = describirOpenCL();
        REGISTRAR("cv::ocl::haveOpenCL()=%d cv::ocl::useOpenCL()=%d | %s", ocl::haveOpenCL(), ocl::useOpenCL(), d.c_str());
        return env->NewStringUTF(d.c_str());
    });
}

JNIEXPORT jboolean JNICALL Java_ups_giiata_estelas_Procesador_openCLDisponible(JNIEnv *env, jclass){
    return protegido<jboolean>(env, JNI_FALSE, []{
        ocl::setUseOpenCL(true);
        return ocl::useOpenCL() ? JNI_TRUE : JNI_FALSE;
    });
}

JNIEXPORT jdouble JNICALL Java_ups_giiata_estelas_Procesador_memoriaMB(JNIEnv *, jclass, jboolean pico){
    return memoriaRAMMB(pico ? "VmHWM:" : "VmRSS:");
}

// Copia los últimos fotogramas: el benchmark mide sobre la copia, sin bloquear al procesador mientras tanto.
JNIEXPORT jlong JNICALL Java_ups_giiata_estelas_Procesador_copiarRecientes(JNIEnv *env, jclass, jlong h){
    return protegido<jlong>(env, 0, [&]{
        const deque<Mat> &recientes = procesador(h).recientes;
        if(recientes.empty()){
            throw ErrorJava("java/lang/IllegalStateException", "todavía no hay fotogramas de la cámara");
        }
        auto *copia = new vector<Mat>();
        for(const Mat &f : recientes){
            copia->push_back(f.clone());
        }
        return reinterpret_cast<jlong>(copia);
    });
}

JNIEXPORT jstring JNICALL Java_ups_giiata_estelas_Procesador_benchmark(JNIEnv *env, jclass, jlong copia, jstring carpeta,
                                                                       jint medidos){
    unique_ptr<vector<Mat>> fotogramas(reinterpret_cast<vector<Mat> *>(copia)); // se libera al salir
    return protegido<jstring>(env, nullptr, [&]{
        if(!fotogramas || carpeta == nullptr){
            throw ErrorJava("java/lang/IllegalArgumentException", "faltan los fotogramas o la carpeta");
        }
        const char *c = env->GetStringUTFChars(carpeta, nullptr);
        string ruta = c;
        env->ReleaseStringUTFChars(carpeta, c);
        string md = benchmarkAndroid(*fotogramas, ruta, medidos);
        REGISTRAR("Benchmark terminado: %s/benchmark_android.md", ruta.c_str());
        return env->NewStringUTF(md.c_str());
    });
}

} // extern "C"

// Entradas del experimento instrumentado, fuera del recorrido normal de cámara.
extern "C" JNIEXPORT jstring JNICALL Java_ups_giiata_estelas_Procesador_validarGPU(JNIEnv *env, jclass){
    return protegido<jstring>(env, nullptr, [&]{
        const string dispositivo = describirOpenCL();
        const int hay = ocl::haveOpenCL(), activo = ocl::useOpenCL();
        REGISTRAR("experimento haveOpenCL=%d useOpenCL=%d | %s", hay, activo, dispositivo.c_str());
        CV_Assert(hay && activo && (ocl::Device::getDefault().type() & ocl::Device::TYPE_GPU));

        constexpr int n = 256;
        Mat izquierda(1, n, CV_32SC1), derecha(1, n, CV_32SC1), salida;
        for(int i = 0; i < n; ++i){
            izquierda.at<int>(0, i) = 3 * i;
            derecha.at<int>(0, i) = 500 - 2 * i;
        }
        UMat a, b, c(1, n, CV_32SC1);
        izquierda.copyTo(a);
        derecha.copyTo(b);
        const char *codigo = "__kernel void suma(__global const int* a, __global const int* b, "
                             "__global int* c) { int i=get_global_id(0); if(i < 256) c[i]=a[i]+b[i]; }";
        string error;
        ocl::Kernel kernel("suma", ocl::ProgramSource("eco_boceto", "suma", codigo, ""), "", &error);
        if(kernel.empty()){
            throw runtime_error("Compilación del kernel OpenCV: " + error);
        }
        kernel.args(ocl::KernelArg::PtrReadOnly(a), ocl::KernelArg::PtrReadOnly(b), ocl::KernelArg::PtrWriteOnly(c));
        size_t global[] = {n};
        CV_Assert(kernel.run(1, global, nullptr, true));
        ocl::finish();
        c.copyTo(salida);
        for(int i = 0; i < n; ++i){
            CV_Assert(salida.at<int>(0, i) == izquierda.at<int>(0, i) + derecha.at<int>(0, i));
        }
        REGISTRAR("experimento kernel OpenCV PASS exact=%d/%d GPU=%s", n, n, dispositivo.c_str());
        return env->NewStringUTF(dispositivo.c_str());
    });
}

extern "C" JNIEXPORT jstring JNICALL Java_ups_giiata_estelas_Procesador_medirOpenCLExperimental(
        JNIEnv *env, jclass, jint ancho, jint alto, jint configuracion, jboolean gpuPrimero){
    return protegido<jstring>(env, nullptr, [&]{
        CV_Assert((ancho == 640 && alto == 480) || (ancho == 1280 && alto == 720));
        CV_Assert(configuracion >= 0 && configuracion < 4);
        ocl::setUseOpenCL(true);
        CV_Assert(ocl::useOpenCL());

        ParametrosEco parametros;
        parametros.capas = 5;
        parametros.separacion = 2;
        parametros.pesoActual = 20;
        parametros.pesoDoG = 10;
        if(configuracion == 1) parametros.kernelPropio = 31;
        if(configuracion == 2) parametros.bilateral = 25;
        if(configuracion == 3) parametros.mediana = 7;

        RNG semilla(42);
        Mat fondo(alto, ancho, CV_8UC3);
        semilla.fill(fondo, RNG::UNIFORM, Scalar(125, 135, 145), Scalar(161, 171, 181));
        vector<Mat> fotogramas;
        for(int i = 0; i < 30; ++i){
            Mat imagen = fondo.clone();
            rectangle(imagen, Rect(ancho / 8, alto / 6, ancho / 4, alto / 3), Scalar(198, 214, 240), FILLED);
            circle(imagen, Point(ancho * (i + 5) / 40, alto * 2 / 3), alto / 12, Scalar(30, 40, 70), FILLED);
            fotogramas.push_back(imagen);
        }

        constexpr int muestras = 60;
        Medicion mediciones[2];
        for(int paso = 0; paso < 2; ++paso){
            const bool gpu = gpuPrimero ? paso == 0 : paso == 1;
            ocl::setUseOpenCL(gpu);
            mediciones[gpu] = medirPipeline(gpu, fotogramas, parametros, muestras);
        }
        ocl::setUseOpenCL(true);
        const Equivalencia equivalencia = compararPipelines(fotogramas, parametros, 30);
        ostringstream csv;
        csv << fixed << setprecision(6);
        const char *nombres[] = {"preset", "dog31", "bilateral25", "mediana7"};
        for(const Medicion &m : mediciones){
            csv << nombres[configuracion] << ',' << ancho << ',' << alto << ',' << (m.openCL ? "OpenCL" : "CPU")
                << ',' << muestras << ',' << m.subida.mediana << ',' << m.nucleo.mediana << ',' << m.bajada.mediana
                << ',' << m.total.mediana << ',' << m.total.p95 << ',' << m.fps << ',' << m.nucleosCPU << ',' << m.ramMB
                << ',' << equivalencia.mae << ',' << equivalencia.psnr << '\n';
        }
        return env->NewStringUTF(csv.str().c_str());
    });
}
