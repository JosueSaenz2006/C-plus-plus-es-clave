package ups.giiata.estelas;

import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNotSame;
import static org.junit.Assert.assertSame;
import static org.junit.Assert.assertTrue;

import android.Manifest;
import android.content.pm.ActivityInfo;

import androidx.lifecycle.Lifecycle;
import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.rule.GrantPermissionRule;

import org.junit.Rule;
import org.junit.Test;
import org.junit.runner.RunWith;

/**
 * Ciclo de vida de la app con la cámara real del dispositivo (en el emulador, su cámara virtual): pausa, reanudación,
 * giro de pantalla, recreación de la actividad y cierre, sin cierres inesperados y sin procesar en pausa.
 */
@RunWith(AndroidJUnit4.class)
public class CicloDeVidaTest {
    @Rule
    public GrantPermissionRule permiso = GrantPermissionRule.grant(Manifest.permission.CAMERA);

    private static int procesados(ActivityScenario<MainActivity> escenario) {
        int[] n = new int[1];
        escenario.onActivity(a -> n[0] = a.procesados);
        return n[0];
    }

    // Espera (hasta 30 s) a que la app procese n fotogramas más.
    private static void esperarFotogramas(ActivityScenario<MainActivity> escenario, int n) throws InterruptedException {
        int inicial = procesados(escenario), actual = inicial;
        long limite = System.currentTimeMillis() + 30000;
        while (actual - inicial < n && System.currentTimeMillis() < limite) {
            Thread.sleep(200);
            actual = procesados(escenario);
        }
        assertTrue("procesó " + (actual - inicial) + " de " + n + " fotogramas", actual - inicial >= n);
    }

    // Filas y columnas del último fotograma procesado.
    private static int[] tamano(ActivityScenario<MainActivity> escenario) {
        int[] t = new int[2];
        escenario.onActivity(a -> {
            t[0] = a.salida.rows();
            t[1] = a.salida.cols();
        });
        return t;
    }

    @Test
    public void porcentajeDeCpuDeUnNucleoYDelTotal() {
        double[] u = MainActivity.porcentajeCPU(1500, 1000, 8); // 1,5 s de CPU en 1 s de reloj
        assertEquals(150.0, u[0], 1e-9);                       // 150 % de un núcleo (más de un hilo trabajando)
        assertEquals(18.75, u[1], 1e-9);                       // = 18,75 % de los 8 núcleos
        assertEquals(0.0, MainActivity.porcentajeCPU(500, 0, 8)[0], 0);       // ventana vacía: sin dividir por 0
        assertEquals(50.0, MainActivity.porcentajeCPU(500, 1000, 0)[1], 1e-9); // núcleos desconocidos: se toma 1
    }

    @Test
    public void pausaReanudaGiraRecreaYCierra() throws InterruptedException {
        try (ActivityScenario<MainActivity> escenario = ActivityScenario.launch(MainActivity.class)) {
            esperarFotogramas(escenario, 10);

            // % de CPU medido de verdad (ventanas de 1 s): mayor que 0 mientras procesa, nunca más que todos los núcleos.
            double[] cpu = new double[1];
            long limite = System.currentTimeMillis() + 10000;
            while (cpu[0] <= 0 && System.currentTimeMillis() < limite) {
                Thread.sleep(250);
                escenario.onActivity(a -> cpu[0] = a.cpuNucleoPct);
            }
            int nucleos = Runtime.getRuntime().availableProcessors();
            assertTrue("CPU del proceso: " + cpu[0] + " % de un núcleo", cpu[0] > 0 && cpu[0] <= 105.0 * nucleos);

            // Pausa (onPause, onStop): la cámara se detiene y no se procesa nada.
            escenario.moveToState(Lifecycle.State.CREATED);
            int enPausa = procesados(escenario);
            Thread.sleep(1500);
            assertEquals("en pausa no se procesan fotogramas", enPausa, procesados(escenario));
            escenario.moveToState(Lifecycle.State.RESUMED);
            esperarFotogramas(escenario, 10);

            // Giro: por configChanges la actividad no se recrea; la cámara se reinicia y entrega el fotograma girado.
            MainActivity[] actividad = new MainActivity[2];
            escenario.onActivity(a -> {
                actividad[0] = a;
                a.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
            });
            Thread.sleep(2000);
            esperarFotogramas(escenario, 10);
            int[] vertical = tamano(escenario);
            escenario.onActivity(a -> a.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE));
            Thread.sleep(2000);
            esperarFotogramas(escenario, 10);
            int[] horizontal = tamano(escenario);
            escenario.onActivity(a -> actividad[1] = a);
            assertSame("girar no recrea la actividad", actividad[0], actividad[1]);
            assertTrue("vertical: más alto que ancho " + vertical[0] + "x" + vertical[1], vertical[0] > vertical[1]);
            assertTrue("horizontal: más ancho que alto " + horizontal[0] + "x" + horizontal[1],
                    horizontal[1] > horizontal[0]);

            // Recreación (p. ej. cambio de tema o idioma): otra actividad y otro procesador, con los mismos parámetros.
            int[][] parametros = new int[2][];
            escenario.onActivity(a -> {
                int[] p = a.parametros.clone();
                p[Procesador.VISTA] = 2;
                p[Procesador.CAPAS] = 7;
                a.parametros = p;
                parametros[0] = p;
            });
            escenario.recreate();
            escenario.onActivity(a -> {
                actividad[1] = a;
                parametros[1] = a.parametros;
            });
            assertNotSame(actividad[0], actividad[1]);
            assertArrayEquals(parametros[0], parametros[1]);
            esperarFotogramas(escenario, 10);
        } // close(): onDestroy detiene la cámara y libera el procesador nativo
    }
}
