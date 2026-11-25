package ups.giiata.estelas;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import android.Manifest;
import android.content.Context;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.os.PowerManager;
import android.os.SystemClock;
import android.system.Os;
import android.util.Log;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;

import androidx.test.core.app.ActivityScenario;
import androidx.test.ext.junit.runners.AndroidJUnit4;
import androidx.test.platform.app.InstrumentationRegistry;

import org.junit.Test;
import org.junit.runner.RunWith;
import org.opencv.core.Core;
import org.opencv.core.CvType;
import org.opencv.core.Mat;
import org.opencv.core.Scalar;

@RunWith(AndroidJUnit4.class)
public class OpenCLExperimento {
    private static final String TAG = "EstelasOCLExperimento";

    @Test
    public void kernelYBenchmarkSintetico() {
        assertTrue(Procesador.openCLDisponible());
        assertFalse(Procesador.validarGPU().isEmpty());
        for (String linea : Core.getBuildInformation().split("\n")) {
            if (linea.contains("OpenCL:") || linea.contains("Parallel framework:") || linea.contains("Custom HAL:")) {
                Log.i(TAG, linea.trim());
            }
        }

        Context app = InstrumentationRegistry.getInstrumentation().getTargetContext();
        PowerManager energia = app.getSystemService(PowerManager.class);
        Log.i(TAG, "configuracion,ancho,alto,pipeline,muestras,subida_mediana_ms,nucleo_mediana_ms,"
                + "bajada_mediana_ms,total_mediana_ms,total_p95_ms,fps_procesamiento,nucleos_cpu,ram_mib,"
                + "mae,psnr_db,orden,termico_antes,termico_despues");
        int[][] resoluciones = {{640, 480}, {1280, 720}};
        for (int r = 0; r < resoluciones.length; ++r) {
            for (int c = 0; c < 4; ++c) {
                boolean gpuPrimero = (r + c) % 2 == 1;
                int antes = energia.getCurrentThermalStatus();
                String[] filas = Procesador.medirOpenCLExperimental(resoluciones[r][0], resoluciones[r][1], c, gpuPrimero).split("\n");
                int despues = energia.getCurrentThermalStatus();
                assertEquals(2, filas.length);
                for (String fila : filas) {
                    Log.i(TAG, fila + "," + (gpuPrimero ? "GPU-CPU" : "CPU-GPU") + "," + antes + "," + despues);
                }
            }
        }
    }

    @Test
    public void fallbackConDispositivoDesactivado() throws Exception {
        Os.setenv("OPENCV_OPENCL_DEVICE", "disabled", true);
        assertFalse(Procesador.openCLDisponible());
        Mat entrada = new Mat(64, 64, CvType.CV_8UC4, new Scalar(90, 110, 130, 255));
        Mat salida = new Mat();
        try (Procesador procesador = new Procesador()) {
            int[] parametros = MainActivity.presetEcoBoceto(procesador.parametros());
            parametros[Procesador.OPENCL] = 1;
            assertEquals(0.0, procesador.procesar(entrada, salida, parametros)[Procesador.T_OPENCL], 0.0);
            assertEquals(64, salida.rows());
            assertEquals(64, salida.cols());
            Log.i(TAG, "fallback PASS OpenCL pedido, UMat ejecutado en CPU; salida RGBA 64x64");
        } finally {
            entrada.release();
            salida.release();
        }
    }

    @Test
    public void camarasBackendYControlDeKernel() throws Exception {
        Context app = InstrumentationRegistry.getInstrumentation().getTargetContext();
        assertEquals("Conceder manualmente el permiso de la cámara a la variante experimental",
                PackageManager.PERMISSION_GRANTED, app.checkSelfPermission(Manifest.permission.CAMERA));
        try (ActivityScenario<MainActivity> escenario = ActivityScenario.launch(MainActivity.class)) {
            registrarVentana(escenario, false, "CPU (Mat)");
            escenario.onActivity(a -> {
                a.findViewById(R.id.botonAjustes).performClick();
                seleccionarBackend(a, true);
            });
            registrarVentana(escenario, false, "OpenCL (UMat)");

            escenario.onActivity(a -> a.setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE));
            SystemClock.sleep(1800);
            escenario.onActivity(a -> {
                VistaCamara camara = a.findViewById(R.id.camara);
                assertTrue("la superficie horizontal debe admitir 1280 px", camara.getWidth() >= 1280);
                camara.disableView();
                camara.setMaxFrameSize(1280, 720);
                camara.enableView();
            });
            registrarVentana(escenario, false, "OpenCL (UMat)");
            escenario.onActivity(a -> seleccionarBackend(a, false));
            registrarVentana(escenario, false, "CPU (Mat)");

            escenario.onActivity(a -> {
                seleccionarBackend(a, true);
                LinearLayout controles = a.findViewById(R.id.controles);
                for (int i = 0; i < controles.getChildCount(); ++i) {
                    View control = controles.getChildAt(i);
                    if (control instanceof SeekBar && "Kernel DoG k".contentEquals(control.getContentDescription())) {
                        ((SeekBar) control).setProgress(((SeekBar) control).getMax());
                    }
                }
                assertEquals(31, a.parametros[Procesador.KERNEL]);
                a.findViewById(R.id.botonCerrarPanel).performClick();
                a.findViewById(R.id.botonCamara).performClick();
            });
            registrarVentana(escenario, true, "OpenCL (UMat)");
            Log.i(TAG, "camaras PASS trasera CPU/OpenCL, frontal OpenCL, control DoG k=31");
        }
    }

    private static void seleccionarBackend(MainActivity a, boolean gpu) {
        LinearLayout controles = a.findViewById(R.id.controles);
        for (int i = 0; i < controles.getChildCount(); ++i) {
            View control = controles.getChildAt(i);
            if (control instanceof Switch && ((Switch) control).getText().toString().equals("OpenCL (GPU)")) {
                assertTrue(control.isEnabled());
                ((Switch) control).setChecked(gpu);
                assertEquals(gpu ? 1 : 0, a.parametros[Procesador.OPENCL]);
                return;
            }
        }
        throw new AssertionError("Falta el control OpenCL");
    }

    private static void registrarVentana(ActivityScenario<MainActivity> escenario, boolean frontal, String pipeline)
            throws InterruptedException {
        SystemClock.sleep(2500); // descarta las primeras ventanas tras el cambio de cámara o backend
        String lado = frontal ? "frontal" : "trasera";
        String[] ventana = {""};
        long limite = SystemClock.elapsedRealtime() + 30000;
        while (ventana[0].isEmpty() && SystemClock.elapsedRealtime() < limite) {
            escenario.onActivity(a -> {
                String metricas = ((TextView) a.findViewById(R.id.metricas)).getText().toString();
                if (a.frontal == frontal && a.findViewById(R.id.enDirecto).getVisibility() == View.VISIBLE
                        && metricas.startsWith(pipeline + " | cámara " + lado)) {
                    ventana[0] = metricas;
                }
            });
            Thread.sleep(200);
        }
        assertFalse("Debe haber fotogramas nuevos de la cámara " + lado + " en " + pipeline, ventana[0].isEmpty());
        Log.i(TAG, "directo " + ventana[0].replace('\n', '|'));
    }
}
