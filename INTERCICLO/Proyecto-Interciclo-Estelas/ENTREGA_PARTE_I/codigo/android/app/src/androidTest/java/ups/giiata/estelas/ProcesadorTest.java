package ups.giiata.estelas;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertThrows;
import static org.junit.Assert.assertTrue;

import android.util.Log;

import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.BeforeClass;
import org.junit.Test;
import org.junit.runner.RunWith;
import org.opencv.android.OpenCVLoader;
import org.opencv.core.Core;
import org.opencv.core.CvType;
import org.opencv.core.Mat;
import org.opencv.core.Point;
import org.opencv.core.Scalar;
import org.opencv.imgproc.Imgproc;

import java.io.File;

/**
 * Puente JNI en un Android real (emulador o teléfono): crear y liberar, fotogramas RGBA, parámetros, historial
 * temporal, OpenCL presente o ausente, errores y benchmark. Los fotogramas son sintéticos: no hace falta la cámara.
 */
@RunWith(AndroidJUnit4.class)
public class ProcesadorTest {
    private static final String TAG = "EstelasPrueba";

    @BeforeClass
    public static void cargarOpenCV() {
        assertTrue(OpenCVLoader.initLocal()); // las clases Java de OpenCV (Mat) necesitan libopencv_java4.so
    }

    // Fondo gris 60 y un cuadrado blanco de 40 x 80 con su borde izquierdo en x.
    private static Mat fotograma(int x) {
        Mat m = new Mat(240, 320, CvType.CV_8UC4, new Scalar(60, 60, 60, 255));
        Imgproc.rectangle(m, new Point(x, 80), new Point(x + 39, 159), new Scalar(255, 255, 255, 255), -1);
        return m;
    }

    private static double diferenciaMedia(Mat a, Mat b) {
        return Core.norm(a, b, Core.NORM_L1) / (a.total() * a.channels());
    }

    @Test
    public void crearYLiberar() {
        Procesador p = new Procesador();
        int[] par = p.parametros();
        assertEquals(Procesador.N_PARAMETROS, par.length);
        assertEquals(5, par[Procesador.CAPAS]);   // valores por defecto del escritorio (ParametrosEco)
        assertEquals(11, par[Procesador.KERNEL]);
        assertEquals(10, par[Procesador.PESO_DOG]); // g = 1,0: el boceto de siempre
        assertEquals(0, par[Procesador.OPENCL]);
        p.close();
        p.close(); // liberar dos veces no falla
        assertThrows(IllegalStateException.class, p::parametros);
        assertThrows(IllegalStateException.class, () -> p.procesar(fotograma(0), new Mat(), par));
    }

    @Test
    public void devuelveRgbaDelMismoTamanoYVistaOriginalExacta() {
        try (Procesador p = new Procesador()) {
            int[] par = p.parametros();
            Mat entrada = fotograma(100), salida = new Mat();
            double[] t = p.procesar(entrada, salida, par);
            assertEquals(7, t.length);
            assertTrue(t[Procesador.T_TOTAL] > 0);
            assertEquals(entrada.size(), salida.size());
            assertEquals(CvType.CV_8UC4, salida.type());
            for (int vista = 0; vista < 4; vista++) { // estelas, original, lado a lado, etapas
                par[Procesador.VISTA] = vista;
                p.procesar(entrada, salida, par);
                assertEquals(entrada.size(), salida.size());
            }
            par[Procesador.VISTA] = 1; // original: RGBA -> BGR -> RGBA no pierde nada
            p.procesar(entrada, salida, par);
            assertEquals(0, Core.norm(entrada, salida, Core.NORM_INF), 0);
            par[Procesador.VISTA] = 0;
            par[Procesador.EFECTO] = 0; // efecto apagado: sale el fotograma original
            p.procesar(entrada, salida, par);
            assertEquals(0, Core.norm(entrada, salida, Core.NORM_INF), 0);
        }
    }

    @Test
    public void conservaElHistorialTemporal() {
        // Sin boceto, 2 capas separadas 1 fotograma y 50 % de peso actual: O = 0,5 S(t) + 0,5 S(t - 1).
        try (Procesador p = new Procesador()) {
            int[] par = p.parametros();
            par[Procesador.BOCETO] = 0;
            par[Procesador.CAPAS] = 2;
            par[Procesador.SEPARACION] = 1;
            par[Procesador.PESO] = 50;
            Mat salida = new Mat();
            p.procesar(fotograma(20), salida, par);
            p.procesar(fotograma(200), salida, par);
            assertEquals(158, salida.get(120, 40)[0], 1);  // posición anterior: (60 + 255) / 2 = 157,5
            assertEquals(158, salida.get(120, 220)[0], 1); // posición actual
            assertEquals(60, salida.get(20, 300)[0], 0);   // fondo
            assertEquals(255, salida.get(120, 40)[3], 0);  // alfa opaco
        }
    }

    @Test
    public void normalizaParametrosFueraDeRango() {
        try (Procesador p = new Procesador()) {
            int[] par = p.parametros();
            par[Procesador.KERNEL] = 12;
            par[Procesador.MEDIANA] = 100;
            par[Procesador.CAPAS] = -3;
            par[Procesador.PESO] = 500;
            par[Procesador.VISTA] = 9;
            par[Procesador.PESO_DOG] = 999;
            Mat salida = new Mat();
            p.procesar(fotograma(50), salida, par);
            int[] usados = p.parametros();
            assertEquals(50, usados[Procesador.PESO_DOG]); // g máximo 5,0
            assertEquals(13, usados[Procesador.KERNEL]);  // impar
            assertEquals(15, usados[Procesador.MEDIANA]);
            assertEquals(1, usados[Procesador.CAPAS]);
            assertEquals(100, usados[Procesador.PESO]);
            assertEquals(3, usados[Procesador.VISTA]);
        }
    }

    @Test
    public void pesoDelKernelDoGOscureceElTrazo() {
        // Boceto sin eco (1 capa): con g = 3 el umbral efectivo del trazo baja a tau / 3 y su pendiente sube: más tinta.
        try (Procesador normal = new Procesador(); Procesador pesado = new Procesador()) {
            int[] par = normal.parametros();
            par[Procesador.CAPAS] = 1;
            int[] parPesado = par.clone();
            parPesado[Procesador.PESO_DOG] = 30;
            Mat a = new Mat(), b = new Mat(), f = fotograma(120);
            normal.procesar(f, a, par);
            pesado.procesar(f, b, parPesado);
            double tintaNormal = 255 - Core.mean(a).val[0], tintaPesada = 255 - Core.mean(b).val[0];
            Log.i(TAG, "Tinta media con g = 1 y g = 3: " + tintaNormal + " / " + tintaPesada);
            assertTrue(tintaNormal > 0);
            assertTrue(tintaPesada > tintaNormal);
            assertEquals(a.size(), b.size());
        }
    }

    @Test
    public void rechazaEntradasInvalidasSinCerrarLaApp() {
        try (Procesador p = new Procesador()) {
            int[] par = p.parametros();
            Mat salida = new Mat();
            assertThrows(IllegalArgumentException.class, () -> p.procesar(fotograma(0), salida, new int[3]));
            assertThrows(IllegalArgumentException.class, () -> p.procesar(fotograma(0), salida, null));
            assertThrows(RuntimeException.class, () -> p.procesar(new Mat(240, 320, CvType.CV_8UC1), salida, par));
            assertThrows(RuntimeException.class, () -> p.procesar(new Mat(), salida, par));
            p.procesar(fotograma(0), salida, par); // después de los errores sigue funcionando
            assertEquals(240, salida.rows());
        }
        long h = Procesador.crear();
        try {
            assertThrows(IllegalArgumentException.class,
                    () -> Procesador.procesar(h, 0, 0, new int[Procesador.N_PARAMETROS]));
        } finally {
            Procesador.liberar(h);
        }
        assertThrows(IllegalStateException.class, () -> Procesador.parametros(0));
    }

    @Test
    public void openCLSiHayDispositivoYCpuSiNo() {
        String descripcion = Procesador.describirOpenCL();
        boolean hay = Procesador.openCLDisponible();
        Log.i(TAG, "OpenCL disponible=" + hay + " | " + descripcion);
        try (Procesador cpu = new Procesador(); Procesador ocl = new Procesador()) {
            int[] par = cpu.parametros();
            int[] parOcl = par.clone();
            parOcl[Procesador.OPENCL] = 1;
            Mat a = new Mat(), b = new Mat();
            double peorMaxima = 0, peorMedia = 0;
            for (int i = 0; i < 12; i++) {
                Mat f = fotograma(20 + 15 * i);
                cpu.procesar(f, a, par);
                double[] t = ocl.procesar(f, b, parOcl);
                assertEquals(hay ? 1.0 : 0.0, t[Procesador.T_OPENCL], 0); // informa si OpenCL estuvo activo de verdad
                peorMaxima = Math.max(peorMaxima, Core.norm(a, b, Core.NORM_INF));
                peorMedia = Math.max(peorMedia, diferenciaMedia(a, b));
            }
            Log.i(TAG, "CPU vs ruta UMat: máxima " + peorMaxima + ", media " + peorMedia);
            if (hay) {
                assertTrue(peorMedia <= 0.5); // mismo criterio que T28 del escritorio
            } else {
                assertTrue(descripcion.startsWith("no disponible"));
                assertEquals(0, peorMaxima, 0); // sin dispositivo, la T-API ejecuta el mismo código de la CPU
            }
        }
    }

    @Test
    public void modoSiluetasCalibraYProcesa() {
        try (Procesador p = new Procesador()) {
            int[] par = p.parametros();
            par[Procesador.MODO] = 1;
            Mat salida = new Mat();
            for (int i = 0; i < 5; i++) {
                p.procesar(fotograma(10 * i), salida, par);
            }
            assertEquals(1, p.parametros()[Procesador.MODO]);
            assertEquals(320, salida.cols());
        }
    }

    @Test
    public void benchmarkConFotogramasYSinEllos() {
        File carpeta = new File(InstrumentationRegistry.getInstrumentation().getTargetContext()
                .getExternalFilesDir(null), "prueba_benchmark");
        try (Procesador p = new Procesador()) {
            int[] par = p.parametros();
            assertThrows(IllegalStateException.class, () -> p.benchmark(carpeta.getAbsolutePath(), 5));
            Mat salida = new Mat();
            for (int i = 0; i < 10; i++) {
                p.procesar(fotograma(10 * i), salida, par);
            }
            assertTrue(carpeta.isDirectory() || carpeta.mkdirs());
            String md = p.benchmark(carpeta.getAbsolutePath(), 5);
            Log.i(TAG, md);
            assertTrue(md.contains("Benchmark en Android"));
            assertTrue(new File(carpeta, "benchmark_android.md").length() > 0);
            assertTrue(new File(carpeta, "benchmark_android.csv").length() > 0);
        }
    }
}
