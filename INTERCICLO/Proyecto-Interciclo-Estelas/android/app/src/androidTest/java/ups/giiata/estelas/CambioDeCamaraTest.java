package ups.giiata.estelas;

import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotSame;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;
import static org.junit.Assume.assumeTrue;

import android.Manifest;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraManager;
import android.view.View;
import android.widget.SeekBar;

import androidx.lifecycle.Lifecycle;
import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import androidx.test.rule.GrantPermissionRule;

import org.junit.Rule;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.function.Predicate;

/**
 * Eco Boceto 1.3: cambio entre la cámara trasera y la frontal, y recuperación cuando una cámara no entrega imágenes.
 * En el emulador se arranca con las dos cámaras (-camera-back emulated -camera-front emulated); en un dispositivo con
 * una sola, las pruebas de cambio se omiten.
 */
@RunWith(AndroidJUnit4.class)
public class CambioDeCamaraTest {
    @Rule
    public GrantPermissionRule permiso = GrantPermissionRule.grant(Manifest.permission.CAMERA);

    private static void esperar(ActivityScenario<MainActivity> e, Predicate<MainActivity> condicion, String que)
            throws InterruptedException {
        boolean[] ok = new boolean[1];
        long limite = System.currentTimeMillis() + 30000;
        while (System.currentTimeMillis() < limite) {
            e.onActivity(a -> ok[0] = condicion.test(a));
            if (ok[0]) {
                return;
            }
            Thread.sleep(250);
        }
        fail("no se cumplió: " + que);
    }

    private static boolean enDirecto(MainActivity a) {
        return a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE;
    }

    private static boolean botonListo(MainActivity a) {
        return a.findViewById(R.id.botonCamara).isEnabled();
    }

    // Lo que el dispositivo tiene de verdad, consultado aparte de la app: {trasera, frontal}.
    private static boolean[] camaras() throws Exception {
        CameraManager gestor = InstrumentationRegistry.getInstrumentation().getTargetContext()
                .getSystemService(CameraManager.class);
        boolean[] hay = new boolean[2];
        for (String id : gestor.getCameraIdList()) {
            Integer lado = gestor.getCameraCharacteristics(id).get(CameraCharacteristics.LENS_FACING);
            hay[0] |= lado != null && lado == CameraCharacteristics.LENS_FACING_BACK;
            hay[1] |= lado != null && lado == CameraCharacteristics.LENS_FACING_FRONT;
        }
        return hay;
    }

    private static boolean dosCamaras() throws Exception {
        boolean[] hay = camaras();
        return hay[0] && hay[1];
    }

    private static void cambiar(ActivityScenario<MainActivity> e) throws InterruptedException {
        esperar(e, CambioDeCamaraTest::botonListo, "el botón de cámara está disponible");
        e.onActivity(a -> a.findViewById(R.id.botonCamara).performClick());
        esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la cámara nueva");
    }

    @Test
    public void elBotonApareceSoloConDosCamaras() throws Exception {
        boolean[] hay = camaras();
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            e.onActivity(a -> {
                assertEquals(hay[0] && hay[1] ? View.VISIBLE : View.GONE, a.findViewById(R.id.botonCamara).getVisibility());
                assertEquals("abre con la trasera si existe", !hay[0] && hay[1], a.frontal);
            });
        }
    }

    @Test
    public void cambiaDeCamaraConservandoParametrosYConHistorialNuevo() throws Exception {
        assumeTrue("el dispositivo no tiene las dos cámaras", dosCamaras());
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la trasera");
            e.onActivity(a -> {
                ((SeekBar) a.findViewById(R.id.barraEstelas)).setProgress(6); // N = 7
                int[] parametros = a.parametros.clone();
                Procesador anterior = a.procesador;
                a.findViewById(R.id.botonCamara).performClick();
                assertTrue(a.frontal);
                assertEquals("EN DIRECTO se apaga durante el cambio", View.GONE,
                        a.findViewById(R.id.enDirecto).getVisibility());
                assertFalse("el botón queda inactivo durante el cambio", botonListo(a));
                assertNotSame("procesador nuevo: el historial no mezcla las dos cámaras", anterior, a.procesador);
                assertArrayEquals("los parámetros del efecto no cambian", parametros, a.parametros);
            });
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con fotogramas de la frontal");
            cambiar(e);
            e.onActivity(a -> {
                assertFalse("de vuelta en la trasera", a.frontal);
                assertEquals(7, a.parametros[Procesador.CAPAS]);
            });
        }
    }

    @Test
    public void dobleToqueCambiaUnaSolaVez() throws Exception {
        assumeTrue("el dispositivo no tiene las dos cámaras", dosCamaras());
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la trasera");
            e.onActivity(a -> {
                View boton = a.findViewById(R.id.botonCamara);
                boton.performClick();
                boton.performClick(); // segunda pulsación durante el cambio: se ignora
                assertTrue("un solo cambio: frontal", a.frontal);
            });
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO tras el doble toque");
        }
    }

    @Test
    public void diezCambiosSinCierresNiAcumulacionDeMemoria() throws Exception {
        assumeTrue("el dispositivo no tiene las dos cámaras", dosCamaras());
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la trasera");
            cambiar(e); // un primer ida y vuelta para que la memoria de referencia ya incluya las dos cámaras
            cambiar(e);
            double antes = Procesador.memoriaMB(false);
            for (int i = 0; i < 10; i++) {
                cambiar(e);
            }
            double despues = Procesador.memoriaMB(false);
            e.onActivity(a -> assertFalse("10 cambios: termina en la trasera", a.frontal));
            assertTrue("RAM del proceso " + antes + " -> " + despues + " MB", despues - antes < 60);
        }
    }

    @Test
    public void pausaYRecreacionConservanLaCamaraElegida() throws Exception {
        assumeTrue("el dispositivo no tiene las dos cámaras", dosCamaras());
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la trasera");
            cambiar(e);
            e.moveToState(Lifecycle.State.CREATED);
            e.moveToState(Lifecycle.State.RESUMED);
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO tras reanudar");
            e.onActivity(a -> assertTrue("sigue la frontal tras pausar", a.frontal));
            e.recreate();
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO tras recrear");
            e.onActivity(a -> assertTrue("sigue la frontal tras recrear", a.frontal));
        }
    }

    // ---------- Recuperación: una cámara que existe pero no entrega imágenes ----------

    private static boolean avisoCamara(MainActivity a) {
        return a.findViewById(R.id.avisoCamara).getVisibility() == View.VISIBLE;
    }

    // Simula la avería: OpenCV solo enciende la cámara si su vista es visible, así que oculta no entrega fotogramas
    // aunque la app la pida (y tampoco la otra cámara mientras siga oculta).
    private static void sinImagen(ActivityScenario<MainActivity> e) throws InterruptedException {
        e.onActivity(a -> a.camara.setVisibility(View.INVISIBLE));
        esperar(e, a -> !enDirecto(a), "EN DIRECTO se apaga sin fotogramas");
    }

    @Test
    public void sinImagenPruebaUnaVezLaOtraCamaraYLuegoAvisa() throws Exception {
        assumeTrue("el dispositivo no tiene las dos cámaras", dosCamaras());
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la trasera");
            int[][] parametros = new int[1][];
            e.onActivity(a -> {
                ((SeekBar) a.findViewById(R.id.barraEstelas)).setProgress(6); // N = 7
                parametros[0] = a.parametros.clone();
            });
            sinImagen(e);
            esperar(e, a -> a.frontal, "prueba la otra cámara tras la espera sin imagen");
            e.onActivity(a -> {
                assertFalse("aún sin aviso fijo: falta ver si la otra cámara responde", avisoCamara(a));
                assertArrayEquals("los parámetros del efecto no cambian", parametros[0], a.parametros);
            });
            esperar(e, CambioDeCamaraTest::avisoCamara, "aviso fijo si la otra cámara tampoco responde");
            Thread.sleep(MainActivity.ESPERA_CAMARA_NS / 1_000_000 + 2000); // más que otra espera completa
            e.onActivity(a -> {
                assertTrue("un solo intento, sin bucle: sigue en la frontal", a.frontal);
                assertTrue("el aviso sigue a la vista", avisoCamara(a));
                a.camara.setVisibility(View.VISIBLE); // la cámara vuelve a funcionar
            });
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO cuando vuelven los fotogramas");
            e.onActivity(a -> {
                assertFalse("el aviso se va con los fotogramas", avisoCamara(a));
                assertEquals(7, a.parametros[Procesador.CAPAS]);
            });
        }
    }

    @Test
    public void pausarCancelaLaRecuperacionPendiente() throws Exception {
        assumeTrue("el dispositivo no tiene las dos cámaras", dosCamaras());
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la trasera");
            sinImagen(e);
            e.moveToState(Lifecycle.State.CREATED); // pausa antes de que se cumpla la espera
            Thread.sleep(MainActivity.ESPERA_CAMARA_NS / 1_000_000 + 2000);
            e.onActivity(a -> {
                assertFalse("en pausa no se cambia de cámara", a.frontal);
                assertFalse("ni se avisa de una avería", avisoCamara(a));
                a.camara.setVisibility(View.VISIBLE);
            });
            e.moveToState(Lifecycle.State.RESUMED);
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO al volver, con la misma cámara");
            e.onActivity(a -> assertFalse(a.frontal));
        }
    }

    @Test
    public void sinPermisoNoSeConfundeConUnFalloDeCamara() throws Exception {
        assumeTrue("el dispositivo no tiene las dos cámaras", dosCamaras());
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la trasera");
            sinImagen(e);
            e.onActivity(a -> { // todo en el hilo principal: el latido no se intercala
                long hace9s = System.nanoTime() - 9_000_000_000L; // como si llevara 9 s sin imagen
                a.camaraDesde = hace9s;
                a.ultimaLlegada = hace9s;
                a.vigilarCamara(false); // lo que hace el latido con el permiso negado
                assertFalse("sin permiso no se cambia de cámara", a.frontal);
                assertFalse("ni se avisa de una avería", avisoCamara(a));
                a.vigilarCamara(true); // la misma espera con permiso sí es un fallo de la cámara
                assertTrue("con permiso, prueba la otra cámara", a.frontal);
                a.camara.setVisibility(View.VISIBLE);
            });
            esperar(e, CambioDeCamaraTest::enDirecto, "EN DIRECTO con la otra cámara");
        }
    }
}
