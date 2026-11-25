package ups.giiata.estelas;

import org.opencv.android.OpenCVLoader;
import org.opencv.core.Mat;

/**
 * Puente con la capa nativa (C++). Aquí no se procesan imágenes: cada llamada va a native-lib.cpp, que usa
 * ProcesadorAndroid y el núcleo EcoBoceto del escritorio.
 * Los métodos de instancia son synchronized: el hilo de la cámara procesa y el hilo principal libera, nunca a la vez.
 */
public final class Procesador implements AutoCloseable {
    static {
        // Como en el tutorial: primero OpenCV (libopencv_java4.so, que también usan las clases Java como Mat) y después
        // la librería propia, que depende de ella.
        if (!OpenCVLoader.initLocal()) {
            throw new UnsatisfiedLinkError("No se pudo cargar OpenCV (libopencv_java4.so)");
        }
        System.loadLibrary("estelas");
    }

    // Posiciones del arreglo de parámetros: el mismo orden que enum Parametro en ProcesadorAndroid.hpp.
    public static final int CAPAS = 0, SEPARACION = 1, PESO = 2, EFECTO = 3, BOCETO = 4, CLAHE = 5, MEDIANA = 6,
            BILATERAL = 7, MORFOLOGIA = 8, KERNEL = 9, TRAZO = 10, COLOR = 11, OPENCL = 12, VISTA = 13, MODO = 14,
            FONDO = 15, PESO_DOG = 16, N_PARAMETROS = 17;
    // Posiciones del arreglo de tiempos (ms) que devuelve procesar().
    public static final int T_ENTRADA = 0, T_SUBIDA = 1, T_NUCLEO = 2, T_BAJADA = 3, T_VISTA = 4, T_TOTAL = 5,
            T_OPENCL = 6;

    private long manejador = crear();

    /** Parámetros actuales; al crear el procesador, los valores por defecto del escritorio. */
    public synchronized int[] parametros() {
        return parametros(activo());
    }

    /** Procesa un fotograma RGBA de la cámara y deja en salida la vista pedida. Devuelve los tiempos nativos. */
    public synchronized double[] procesar(Mat rgba, Mat salida, int[] parametros) {
        return procesar(activo(), rgba.getNativeObjAddr(), salida.getNativeObjAddr(), parametros);
    }

    /** Benchmark CPU vs OpenCL con los últimos fotogramas de la cámara. Tarda minutos: no usar en el hilo principal. */
    public String benchmark(String carpeta, int medidos) {
        long copia;
        synchronized (this) {
            copia = copiarRecientes(activo());
        }
        return benchmark(copia, carpeta, medidos); // mide sobre la copia, sin bloquear al procesador
    }

    @Override
    public synchronized void close() {
        liberar(manejador);
        manejador = 0;
    }

    private long activo() {
        if (manejador == 0) {
            throw new IllegalStateException("el procesador ya fue liberado");
        }
        return manejador;
    }

    public static native String describirOpenCL();

    public static native boolean openCLDisponible();

    public static native double memoriaMB(boolean pico);

    // Llamadas directas a la capa nativa (visibles en el paquete para las pruebas instrumentadas).
    static native String validarGPU();

    static native String medirOpenCLExperimental(int ancho, int alto, int configuracion, boolean gpuPrimero);

    static native long crear();

    static native void liberar(long manejador);

    static native int[] parametros(long manejador);

    static native double[] procesar(long manejador, long rgba, long salida, int[] parametros);

    static native long copiarRecientes(long manejador);

    static native String benchmark(long copia, String carpeta, int medidos);
}
