package ups.giiata.estelas;

import static org.junit.Assert.assertTrue;

import android.util.Log;

import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.opencv.core.Core;
import org.opencv.core.CvType;
import org.opencv.core.Mat;
import org.opencv.core.Point;
import org.opencv.core.Rect;
import org.opencv.core.Scalar;
import org.opencv.imgcodecs.Imgcodecs;
import org.opencv.imgproc.Imgproc;

import java.io.File;
import java.util.Locale;

/**
 * Efecto principal con movimiento. Es una SECUENCIA SINTÉTICA DE PRUEBA: no es una cámara real ni la cámara del
 * emulador. Una figura oscura cruza una franja lisa, y arriba y abajo hay franjas fijas. Cada fotograma pasa por la
 * misma capa nativa que la cámara (Procesador.procesar: JNI + C++) con el preset Eco Boceto y 1, 5 y 9 capas.
 * Los fotogramas (entrada | salida) quedan en la carpeta de la app, en secuencia_sintetica/, para armar un clip.
 */
@RunWith(AndroidJUnit4.class)
public class EfectoEnMovimientoTest {
    private static final int ANCHO = 640, ALTO = 480, PASO = 16, RADIO = 36, Y = 240;
    private static final int FRANJA_ARRIBA = 150, FRANJA_ABAJO = 330, POR_TRAMO = 30;

    // Fondo fijo: rectángulos arriba y abajo (bordes quietos) y una franja lisa por la que se mueve la figura.
    private static void dibujar(Mat rgba, int x) {
        rgba.setTo(new Scalar(200, 200, 200, 255));
        for (int c = 0; c < ANCHO; c += 40) {
            Imgproc.rectangle(rgba, new Point(c, 0), new Point(c + 19, FRANJA_ARRIBA - 10),
                    new Scalar(90, 90, 90, 255), -1);
            Imgproc.rectangle(rgba, new Point(c, FRANJA_ABAJO + 10), new Point(c + 19, ALTO - 1),
                    new Scalar(90, 90, 90, 255), -1);
        }
        Imgproc.circle(rgba, new Point(x, Y), RADIO, new Scalar(40, 40, 40, 255), -1);
    }

    // Longitud de la estela en px: la columna más lejana detrás de la figura con trazo (gris < 245) en la franja.
    private static int longitudEstela(Mat salidaRgba, int x) {
        Mat gris = new Mat();
        Imgproc.cvtColor(salidaRgba, gris, Imgproc.COLOR_RGBA2GRAY);
        int borde = x - RADIO - 12; // fuera de la figura actual y de su trazo dilatado
        int lejos = 0;
        for (int c = borde; c >= 0; c--) {
            if (Core.minMaxLoc(gris.submat(new Rect(c, FRANJA_ARRIBA, 1, FRANJA_ABAJO - FRANJA_ARRIBA))).minVal < 245) {
                lejos = borde - c + 1;
            }
        }
        return lejos;
    }

    @Test
    public void lasEstelasSiguenAlMovimientoYCrecenConLasCapas() {
        File carpeta = new File(InstrumentationRegistry.getInstrumentation().getTargetContext()
                .getExternalFilesDir(null), "secuencia_sintetica");
        File[] viejos = carpeta.listFiles();
        if (viejos != null) {
            for (File f : viejos) {
                assertTrue(f.delete());
            }
        }
        assertTrue(carpeta.isDirectory() || carpeta.mkdirs());

        int[] capas = {1, 5, 9};
        int[] longitud = new int[capas.length];
        Mat[] ultimo = new Mat[capas.length];
        try (Procesador procesador = new Procesador()) {
            int[] p = MainActivity.presetEcoBoceto(procesador.parametros());
            Mat entrada = new Mat(ALTO, ANCHO, CvType.CV_8UC4), salida = new Mat(ALTO, ANCHO, CvType.CV_8UC4);
            Mat par = new Mat(ALTO, 2 * ANCHO, CvType.CV_8UC4), bgr = new Mat();
            for (int tramo = 0; tramo < capas.length; tramo++) {
                p[Procesador.CAPAS] = capas[tramo]; // como mover «Estelas» en directo, sin reiniciar el procesador
                int x = 0;
                for (int i = 0; i < POR_TRAMO; i++) {
                    x = 80 + i * PASO;
                    dibujar(entrada, x);
                    procesador.procesar(entrada, salida, p);
                    entrada.copyTo(par.submat(new Rect(0, 0, ANCHO, ALTO)));
                    salida.copyTo(par.submat(new Rect(ANCHO, 0, ANCHO, ALTO)));
                    Imgproc.cvtColor(par, bgr, Imgproc.COLOR_RGBA2BGR);
                    Imgcodecs.imwrite(new File(carpeta, String.format(Locale.US, "f%03d_N%d.png",
                            tramo * POR_TRAMO + i, capas[tramo])).getPath(), bgr);
                }
                longitud[tramo] = longitudEstela(salida, x);
                ultimo[tramo] = salida.clone();
            }
        }
        Log.i("EstelasPrueba", "Longitud de la estela con N = 1, 5 y 9: " + longitud[0] + " / " + longitud[1]
                + " / " + longitud[2] + " px (la copia más vieja está a (N - 1) x Δ x 16 = 0 / 128 / 256 px)");

        // Sin capas no hay estela; con más capas la estela llega más lejos, según (N - 1) Δ x paso.
        assertTrue("N = 1: sin estela, midió " + longitud[0], longitud[0] <= 4);
        assertTrue("N = 5: ~128 px, midió " + longitud[1], longitud[1] >= 100 && longitud[1] <= 150);
        assertTrue("N = 9: ~256 px, midió " + longitud[2], longitud[2] >= 230 && longitud[2] <= 280);

        // Lo quieto no deja estela: las franjas fijas salen iguales con 1 y con 9 capas.
        Mat diferencia = new Mat();
        Rect arriba = new Rect(0, 0, ANCHO, FRANJA_ARRIBA - 10);
        Core.absdiff(ultimo[0].submat(arriba), ultimo[2].submat(arriba), diferencia);
        Imgproc.cvtColor(diferencia, diferencia, Imgproc.COLOR_RGBA2GRAY);
        double maxima = Core.minMaxLoc(diferencia).maxVal;
        assertTrue("las franjas fijas no cambian con las capas, diferencia " + maxima, maxima <= 1);
    }
}
