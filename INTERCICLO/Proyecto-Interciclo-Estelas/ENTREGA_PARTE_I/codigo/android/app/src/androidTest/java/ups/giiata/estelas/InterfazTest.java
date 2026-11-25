package ups.giiata.estelas;

import static org.junit.Assert.assertArrayEquals;
import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertNotNull;
import static org.junit.Assert.assertTrue;
import static org.junit.Assert.fail;

import android.Manifest;
import android.app.Instrumentation;
import android.content.Context;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.RadioGroup;
import android.widget.SeekBar;
import android.widget.TextView;

import androidx.lifecycle.Lifecycle;
import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;
import androidx.test.rule.GrantPermissionRule;

import org.junit.Rule;
import org.junit.Test;
import org.junit.runner.RunWith;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.function.Predicate;

/**
 * Interfaz Eco Boceto: preset al abrir, controles principales, panel avanzado completo, ayuda, indicador EN DIRECTO,
 * backend real sin OpenCL, permiso de cámara, giro y recreación. Con la cámara real del dispositivo (en el emulador,
 * su cámara virtual).
 */
@RunWith(AndroidJUnit4.class)
public class InterfazTest {
    @Rule
    public GrantPermissionRule permiso = GrantPermissionRule.grant(Manifest.permission.CAMERA);

    // Espera (hasta 30 s) a que se cumpla la condición en el hilo principal de la actividad.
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

    private static String texto(MainActivity a, int id) {
        return ((TextView) a.findViewById(id)).getText().toString();
    }

    private static int estelas(MainActivity a) {
        return ((SeekBar) a.findViewById(R.id.barraEstelas)).getProgress();
    }

    private static int opcionMarcada(MainActivity a) {
        return ((RadioGroup) a.findViewById(R.id.selectorVista)).getCheckedRadioButtonId();
    }

    // Primer texto (también botones e interruptores) que contiene el contenido buscado.
    private static TextView buscar(View v, String contenido) {
        if (v instanceof TextView && ((TextView) v).getText().toString().contains(contenido)) {
            return (TextView) v;
        }
        if (v instanceof ViewGroup) {
            for (int i = 0; i < ((ViewGroup) v).getChildCount(); i++) {
                TextView t = buscar(((ViewGroup) v).getChildAt(i), contenido);
                if (t != null) {
                    return t;
                }
            }
        }
        return null;
    }

    // Textos de los botones, interruptores y opciones, y nombres de los deslizadores, del panel avanzado.
    private static void recolectar(View v, List<String> nombres, Map<String, SeekBar> barras) {
        if (v instanceof SeekBar) {
            nombres.add(String.valueOf(v.getContentDescription()));
            barras.put(String.valueOf(v.getContentDescription()), (SeekBar) v);
        } else if (v instanceof Button) {
            nombres.add(((Button) v).getText().toString());
        } else if (v instanceof ViewGroup) {
            for (int i = 0; i < ((ViewGroup) v).getChildCount(); i++) {
                recolectar(((ViewGroup) v).getChildAt(i), nombres, barras);
            }
        }
    }

    @Test
    public void abreEnEcoBocetoConElPresetValidado() {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            e.onActivity(a -> {
                int[] p = a.parametros;
                assertEquals(5, p[Procesador.CAPAS]);
                assertEquals(2, p[Procesador.SEPARACION]);
                assertEquals(20, p[Procesador.PESO]);
                assertEquals(10, p[Procesador.PESO_DOG]); // g = 1,0
                assertEquals(0, p[Procesador.MODO]);
                assertEquals(MainActivity.VISTA_ESTELAS, p[Procesador.VISTA]);
                assertEquals(1, p[Procesador.EFECTO]);
                assertEquals(1, p[Procesador.BOCETO]);
                assertEquals(R.id.opcionEcoBoceto, opcionMarcada(a));
                assertEquals(4, estelas(a)); // 5 capas = el fotograma actual + 4 estelas
                assertEquals("Estelas: 4", texto(a, R.id.etiquetaEstelas));
                assertEquals("lo técnico queda oculto al abrir", View.GONE, a.findViewById(R.id.panel).getVisibility());
            });
        }
    }

    @Test
    public void selectorEstelasYRestablecer() {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            e.onActivity(a -> {
                a.findViewById(R.id.opcionOriginal).performClick();
                assertEquals(MainActivity.VISTA_ORIGINAL, a.parametros[Procesador.VISTA]);
                assertEquals(R.id.opcionOriginal, opcionMarcada(a));

                ((SeekBar) a.findViewById(R.id.barraEstelas)).setProgress(8);
                assertEquals(9, a.parametros[Procesador.CAPAS]);
                assertEquals("Estelas: 8", texto(a, R.id.etiquetaEstelas));

                // Cambios hechos en el panel avanzado que el botón ↺ debe deshacer (menos el backend y el fondo).
                int[] p = a.parametros.clone();
                p[Procesador.KERNEL] = 31;
                p[Procesador.BILATERAL] = 0;
                p[Procesador.PESO_DOG] = 30;
                p[Procesador.MODO] = 1;
                p[Procesador.FONDO] = 3;
                a.parametros = p;
                a.findViewById(R.id.botonRestablecer).performClick();
                int[] esperado = a.preset.clone();
                esperado[Procesador.OPENCL] = p[Procesador.OPENCL];
                esperado[Procesador.FONDO] = 3; // restablecer no dispara una recaptura del fondo
                assertArrayEquals(esperado, a.parametros);
                assertEquals(4, estelas(a));
                assertEquals(R.id.opcionEcoBoceto, opcionMarcada(a));

                // Las barras del panel avanzado también vuelven al preset.
                List<String> nombres = new ArrayList<>();
                Map<String, SeekBar> barras = new HashMap<>();
                recolectar(a.findViewById(R.id.controles), nombres, barras);
                SeekBar kernel = barras.get("Kernel DoG k");
                assertEquals((a.preset[Procesador.KERNEL] - 3) / 2, kernel.getProgress());
            });
        }
    }

    @Test
    public void panelAvanzadoConservaTodasLasFunciones() {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            e.onActivity(a -> {
                View panel = a.findViewById(R.id.panel);
                a.findViewById(R.id.botonAjustes).performClick();
                assertEquals(View.VISIBLE, panel.getVisibility());

                List<String> nombres = new ArrayList<>();
                Map<String, SeekBar> barras = new HashMap<>();
                recolectar(a.findViewById(R.id.controles), nombres, barras);
                for (String esperado : new String[]{"Eco + boceto", "Siluetas (interciclo)", "Estelas", "Original",
                        "Original | Estelas", "Etapas del boceto", "OpenCL (GPU)", "Efecto", "Boceto (estela de bocetos)",
                        "Capas N", "Separación Δ (fotogramas)", "Peso del fotograma actual (%)", "Kernel DoG k",
                        "Peso del kernel DoG g x 10 (10 = 1,0)", "1 CLAHE, límite x10 (0 = sin filtro)",
                        "2 Mediana (1 = sin filtro)", "3 Bilateral d (0 = sin filtro)",
                        "4 Dilatación del trazo (1 = sin filtro)", "Umbral del trazo τ", "Color bajo el trazo (%)",
                        "Recapturar fondo (siluetas)", "Benchmark CPU vs OpenCL"}) {
                    assertTrue("falta en el panel avanzado: " + esperado, nombres.contains(esperado));
                }
                assertNotNull("métricas completas en el panel", a.findViewById(R.id.metricas));

                // Un cambio en el panel se refleja en la barra principal.
                barras.get("Capas N").setProgress(2); // N = 3
                assertEquals(3, a.parametros[Procesador.CAPAS]);
                assertEquals(2, estelas(a));

                a.findViewById(R.id.botonCerrarPanel).performClick();
                assertEquals(View.GONE, panel.getVisibility());
            });
        }
    }

    @Test
    public void enDirectoYBackendRealSinOpenCL() throws InterruptedException {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, a -> a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE,
                    "EN DIRECTO mientras se procesan fotogramas");
            esperar(e, a -> texto(a, R.id.rendimiento).contains("FPS · CPU"), "rendimiento compacto: FPS y CPU");
            esperar(e, a -> buscar(a.findViewById(R.id.controles), "Dispositivo: ") != null
                    || buscar(a.findViewById(R.id.controles), "Se usa la CPU") != null, "detección OpenCL de la app");
            boolean[] hayOpenCL = new boolean[1];
            e.onActivity(a -> hayOpenCL[0] = buscar(a.findViewById(R.id.controles), "OpenCL (GPU)").isEnabled());
            if (!hayOpenCL[0]) { // si el backend no está disponible, comprobar el fallback mostrado
                esperar(e, a -> buscar(a.findViewById(R.id.controles), "Se usa la CPU") != null,
                        "aviso de OpenCL no disponible");
                e.onActivity(a -> assertTrue("sin dispositivo, el interruptor OpenCL queda inactivo",
                        !buscar(a.findViewById(R.id.controles), "OpenCL (GPU)").isEnabled()));
                e.onActivity(a -> {
                    int[] p = a.parametros.clone();
                    p[Procesador.OPENCL] = 1;
                    a.parametros = p;
                });
                esperar(e, a -> texto(a, R.id.rendimiento).contains("CPU (OpenCL pedido, no disponible)"),
                        "backend pedido (OpenCL) distinto del real (CPU)");
            }
            e.moveToState(Lifecycle.State.CREATED); // pausa: sin fotogramas, sin «EN DIRECTO»
            e.onActivity(a -> assertEquals(View.GONE, a.findViewById(R.id.enDirecto).getVisibility()));
            e.moveToState(Lifecycle.State.RESUMED);
            esperar(e, a -> a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE, "EN DIRECTO al reanudar");
        }
    }

    @Test
    public void ayudaYPermisoDeCamara() throws Exception {
        Context app = InstrumentationRegistry.getInstrumentation().getTargetContext();
        String[] pedidos = app.getPackageManager().getPackageInfo(app.getPackageName(),
                PackageManager.GET_PERMISSIONS).requestedPermissions;
        assertTrue(Arrays.asList(pedidos).contains(Manifest.permission.CAMERA));
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, a -> a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE,
                    "la cámara funciona con el permiso concedido");
            e.onActivity(a -> {
                assertEquals("sin aviso de permiso si ya está concedido", View.GONE,
                        a.findViewById(R.id.mensaje).getVisibility());
                a.findViewById(R.id.botonAyuda).performClick();
                assertTrue(a.ayuda.isShowing());
                String guia = ((TextView) a.ayuda.findViewById(android.R.id.message)).getText().toString();
                assertTrue(guia.contains("Concede el permiso de cámara"));
                assertTrue(guia.contains("cámara fija"));
                assertTrue("no promete reconocer personas", guia.contains("no reconoce personas"));
                a.ayuda.dismiss();
            });
        }
    }

    @Test
    public void giroYRecreacionConservanLaInterfaz() throws InterruptedException {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            e.onActivity(a -> {
                ((SeekBar) a.findViewById(R.id.barraEstelas)).setProgress(6); // N = 7
                a.findViewById(R.id.opcionOriginal).performClick();
                a.findViewById(R.id.botonAjustes).performClick();
                a.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_PORTRAIT);
            });
            Thread.sleep(2000);
            e.onActivity(a -> {
                assertEquals(7, a.parametros[Procesador.CAPAS]);
                assertEquals("vertical: el panel abajo", Gravity.BOTTOM,
                        ((FrameLayout.LayoutParams) a.findViewById(R.id.panel).getLayoutParams()).gravity);
                a.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);
            });
            Thread.sleep(2000);
            e.onActivity(a -> assertEquals("horizontal: el panel a la derecha", Gravity.END,
                    ((FrameLayout.LayoutParams) a.findViewById(R.id.panel).getLayoutParams()).gravity));
            e.recreate(); // otra actividad: los parámetros vuelven del estado guardado y la interfaz los refleja
            e.onActivity(a -> {
                assertEquals(7, a.parametros[Procesador.CAPAS]);
                assertEquals(6, estelas(a));
                assertEquals(R.id.opcionOriginal, opcionMarcada(a));
            });
            esperar(e, a -> a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE, "procesa tras recrearse");
            e.onActivity(a -> a.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED));
        }
    }

    @Test
    public void atrasCierraInformePanelYAyudaAntesDeSalir() throws InterruptedException {
        Instrumentation instrumentacion = InstrumentationRegistry.getInstrumentation();
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            e.onActivity(a -> {
                a.findViewById(R.id.botonAjustes).performClick();
                a.mostrarInforme("Informe de rendimiento de prueba");
            });
            instrumentacion.sendKeyDownUpSync(KeyEvent.KEYCODE_BACK); // 1.º el informe, que está encima
            e.onActivity(a -> {
                assertEquals(View.GONE, a.findViewById(R.id.panelInforme).getVisibility());
                assertEquals(View.VISIBLE, a.findViewById(R.id.panel).getVisibility());
            });
            instrumentacion.sendKeyDownUpSync(KeyEvent.KEYCODE_BACK); // 2.º el panel avanzado
            e.onActivity(a -> assertEquals(View.GONE, a.findViewById(R.id.panel).getVisibility()));
            assertEquals("Atrás no cerró la app mientras había algo abierto", Lifecycle.State.RESUMED, e.getState());

            e.onActivity(a -> a.findViewById(R.id.botonAyuda).performClick());
            esperar(e, a -> a.ayuda.getWindow().getDecorView().hasWindowFocus(), "la ayuda recibe el foco");
            instrumentacion.sendKeyDownUpSync(KeyEvent.KEYCODE_BACK); // la ayuda se cierra con Atrás
            esperar(e, a -> !a.ayuda.isShowing(), "Atrás cierra la ayuda");
            assertEquals(Lifecycle.State.RESUMED, e.getState());
            // Mientras se retira la ventana de la ayuda ninguna tiene el foco y Android descarta la tecla
            // («no window has focus»): se espera a que la actividad lo recupere.
            esperar(e, a -> a.hasWindowFocus(), "la actividad recupera el foco al cerrarse la ayuda");

            instrumentacion.sendKeyDownUpSync(KeyEvent.KEYCODE_BACK); // sin nada abierto: sale de la app
            long limite = System.currentTimeMillis() + 10000;
            while (e.getState() == Lifecycle.State.RESUMED && System.currentTimeMillis() < limite) {
                Thread.sleep(200);
            }
            assertTrue("sin capas abiertas, Atrás sale de la app", e.getState() != Lifecycle.State.RESUMED);
        }
    }

    @Test
    public void sinPermisoExplicaComoRecuperarlo() {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            e.onActivity(a -> {
                TextView aviso = a.findViewById(R.id.mensaje);
                a.mostrarEstadoPermiso(false); // lo que hace la app cuando el permiso está negado
                assertEquals(View.VISIBLE, aviso.getVisibility());
                String texto = aviso.getText().toString();
                assertTrue(texto, texto.contains("necesita la cámara") && texto.contains("Permisos → Cámara → Permitir"));
                assertTrue("el aviso abre los permisos de la app al tocarlo", aviso.hasOnClickListeners());
                a.mostrarEstadoPermiso(true);
                assertEquals(View.GONE, aviso.getVisibility());
            });
        }
    }

    @Test
    public void enDirectoSeApagaSiDejanDeLlegarFotogramas() throws InterruptedException {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            esperar(e, a -> a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE, "EN DIRECTO con fotogramas");
            e.onActivity(a -> a.camara.disableView()); // la cámara deja de entregar; la actividad sigue abierta
            esperar(e, a -> a.findViewById(R.id.enDirecto).getVisibility() == View.GONE,
                    "EN DIRECTO se apaga sin fotogramas");
            assertEquals(Lifecycle.State.RESUMED, e.getState());
            e.onActivity(a -> a.camara.enableView());
            esperar(e, a -> a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE,
                    "EN DIRECTO vuelve con los fotogramas");
        }
    }

    @Test
    public void pausaYReanudacionConservanLaConfiguracion() {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            int[][] antes = new int[1][];
            e.onActivity(a -> {
                ((SeekBar) a.findViewById(R.id.barraEstelas)).setProgress(7); // N = 8
                a.findViewById(R.id.opcionOriginal).performClick();
                int[] p = a.parametros.clone();
                p[Procesador.KERNEL] = 21;
                a.parametros = p;
                antes[0] = p;
            });
            e.moveToState(Lifecycle.State.CREATED); // onPause + onStop
            e.moveToState(Lifecycle.State.RESUMED);
            e.onActivity(a -> {
                assertArrayEquals(antes[0], a.parametros);
                assertEquals(7, estelas(a));
                assertEquals(R.id.opcionOriginal, opcionMarcada(a));
            });
        }
    }

    // En vertical, en el Galaxy A56, el botón de ajustes quedaba cortado en el borde derecho de la barra superior.
    @Test
    public void botonesEnterosEnVerticalYHorizontal() throws InterruptedException {
        try (ActivityScenario<MainActivity> e = ActivityScenario.launch(MainActivity.class)) {
            for (int orientacion : new int[]{ActivityInfo.SCREEN_ORIENTATION_PORTRAIT,
                    ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE}) {
                e.onActivity(a -> a.setRequestedOrientation(orientacion));
                Thread.sleep(2000);
                e.onActivity(a -> {
                    // Peor caso, medido aquí mismo para que el indicador no cambie entre medio: EN DIRECTO encendido
                    // y el texto más largo que puede mostrar el indicador.
                    a.findViewById(R.id.enDirecto).setVisibility(View.VISIBLE);
                    ((TextView) a.findViewById(R.id.rendimiento)).setText("30 FPS · CPU (OpenCL pedido, no disponible)");
                    View barra = a.findViewById(R.id.barraSuperior);
                    barra.measure(View.MeasureSpec.makeMeasureSpec(barra.getWidth(), View.MeasureSpec.EXACTLY),
                            View.MeasureSpec.makeMeasureSpec(0, View.MeasureSpec.UNSPECIFIED));
                    barra.layout(barra.getLeft(), barra.getTop(), barra.getRight(),
                            barra.getTop() + barra.getMeasuredHeight());
                    for (int id : new int[]{R.id.botonAyuda, R.id.botonAjustes, R.id.botonCamara, R.id.botonRestablecer}) {
                        View b = a.findViewById(id);
                        if (b.getVisibility() != View.VISIBLE) {
                            continue; // el de cámara solo aparece con dos cámaras
                        }
                        View fila = (View) b.getParent();
                        String que = b.getContentDescription() + (orientacion == ActivityInfo.SCREEN_ORIENTATION_PORTRAIT
                                ? " (vertical)" : " (horizontal)");
                        assertTrue(que + " entero dentro de su barra: " + b.getLeft() + "–" + b.getRight() + " de "
                                + fila.getWidth(), b.getLeft() >= 0 && b.getRight() <= fila.getWidth() - fila.getPaddingRight());
                        assertTrue(que + " con su tamaño completo", b.getWidth() > 0 && b.getHeight() > 0);
                        assertTrue(que + " responde al toque", b.isEnabled() && b.hasOnClickListeners());
                    }
                });
            }
            e.onActivity(a -> a.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED));
        }
    }
}
