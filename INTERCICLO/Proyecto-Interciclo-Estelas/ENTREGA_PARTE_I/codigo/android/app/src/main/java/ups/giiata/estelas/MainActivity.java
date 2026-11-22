package ups.giiata.estelas;

import android.Manifest;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.Insets;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.os.Process;
import android.util.Log;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;

import org.opencv.android.CameraActivity;
import org.opencv.android.CameraBridgeViewBase;
import org.opencv.core.CvType;
import org.opencv.core.Mat;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.io.PrintWriter;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Date;
import java.util.List;
import java.util.Locale;

import static android.view.ViewGroup.LayoutParams.MATCH_PARENT;

/**
 * Etapa 4: interfaz de la app (cámara, vistas, controles y métricas). No procesa imágenes: cada fotograma va a la capa
 * nativa (Procesador -> C++), que usa el mismo núcleo EcoBoceto del escritorio.
 * La cámara entrega los fotogramas en su propio hilo (onCameraFrame): el procesamiento nunca ocupa el hilo principal.
 */
public class MainActivity extends CameraActivity implements CameraBridgeViewBase.CvCameraViewListener2 {
    private static final String TAG = "Estelas";
    private static final String[] TERMICO = {"ninguno", "leve", "moderado", "severo", "crítico", "emergencia",
            "apagado"};

    private VistaCamara camara;
    private Procesador procesador;
    volatile int[] parametros; // la interfaz reemplaza el arreglo en cada cambio; la cámara lee el último
    volatile Mat salida; // parametros y salida son visibles en el paquete para las pruebas de ciclo de vida
    private TextView metricas, informe, textoOpenCL;
    private View panelInforme;
    private Switch interruptorOpenCL;
    private volatile boolean visible, enBenchmark;
    private volatile String dispositivoOpenCL = "comprobando…";
    volatile int procesados; // fotogramas procesados sin error (lo leen las pruebas de ciclo de vida)

    // Ventana de ~1 s: sus medianas se muestran y se agregan a registro_*.csv (evolución bajo carga prolongada).
    private final ArrayList<double[]> ventana = new ArrayList<>();
    private volatile long inicioVentana;
    private long cpuVentana; // ms de CPU del proceso (todos sus hilos) al empezar la ventana
    volatile double cpuNucleoPct; // último % de CPU de un núcleo (lo leen las pruebas de ciclo de vida)
    private static final int NUCLEOS = Runtime.getRuntime().availableProcessors();
    private long inicioSesion;
    private File archivoRegistro;
    private volatile PrintWriter registro;

    @Override
    protected void onCreate(Bundle estado) {
        super.onCreate(estado);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); // pruebas largas sin apagar la pantalla
        setContentView(R.layout.activity_main);
        // Desde Android 15 la ventana ocupa toda la pantalla: los controles se apartan de las barras y del recorte.
        findViewById(R.id.raiz).setOnApplyWindowInsetsListener((v, insets) -> {
            if (Build.VERSION.SDK_INT >= 30) {
                Insets i = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                v.setPadding(i.left, i.top, i.right, i.bottom);
            }
            return insets;
        });

        procesador = new Procesador();
        int[] guardados = estado == null ? null : estado.getIntArray("parametros");
        parametros = guardados != null && guardados.length == Procesador.N_PARAMETROS ? guardados
                : procesador.parametros();

        camara = findViewById(R.id.camara);
        camara.setCvCameraViewListener(this);
        camara.setMaxFrameSize(640, 480); // resolución de referencia del benchmark del escritorio
        metricas = findViewById(R.id.metricas);
        informe = findViewById(R.id.informe);
        panelInforme = findViewById(R.id.panelInforme);
        panelInforme.setOnClickListener(v -> panelInforme.setVisibility(View.GONE));
        View panel = findViewById(R.id.panel);
        findViewById(R.id.botonControles).setOnClickListener(
                v -> panel.setVisibility(panel.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE));
        construirControles(findViewById(R.id.controles));
        acomodar(getResources().getConfiguration());
        archivoRegistro = new File(getExternalFilesDir(null), "registro_" + marca() + ".csv");

        // Activar el runtime OpenCL puede tardar: se comprueba fuera del hilo principal. Sin dispositivo, solo CPU.
        new Thread(() -> {
            String descripcion = Procesador.describirOpenCL();
            boolean hay = Procesador.openCLDisponible();
            dispositivoOpenCL = hay ? descripcion : "no disponible";
            runOnUiThread(() -> {
                interruptorOpenCL.setEnabled(hay);
                if (!hay) {
                    interruptorOpenCL.setChecked(false);
                }
                textoOpenCL.setText(hay ? "Dispositivo: " + descripcion
                        : "OpenCL " + descripcion + ". Se usa la CPU; cv::UMat no da aceleración sin un dispositivo.");
            });
        }, "deteccion-opencl").start();
    }

    // Horizontal: cámara y panel lado a lado; vertical: el panel debajo. Al girar, la actividad no se recrea
    // (configChanges en el manifiesto), así que se reacomoda aquí.
    private void acomodar(Configuration configuracion) {
        boolean horizontal = configuracion.orientation == Configuration.ORIENTATION_LANDSCAPE;
        float dp = getResources().getDisplayMetrics().density;
        ((LinearLayout) findViewById(R.id.raiz)).setOrientation(
                horizontal ? LinearLayout.HORIZONTAL : LinearLayout.VERTICAL);
        findViewById(R.id.zonaCamara).setLayoutParams(horizontal ? new LinearLayout.LayoutParams(0, MATCH_PARENT, 1)
                : new LinearLayout.LayoutParams(MATCH_PARENT, 0, 1));
        findViewById(R.id.panel).setLayoutParams(horizontal
                ? new LinearLayout.LayoutParams((int) (300 * dp), MATCH_PARENT)
                : new LinearLayout.LayoutParams(MATCH_PARENT, (int) (260 * dp)));
    }

    @Override
    public void onConfigurationChanged(Configuration configuracion) {
        super.onConfigurationChanged(configuracion);
        acomodar(configuracion);
    }

    @Override
    protected void onResume() {
        super.onResume();
        visible = true;
        if (checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED) {
            metricas.setText("Sin permiso de cámara: concédalo para ver el efecto.");
        }
        if (!enBenchmark) {
            camara.enableView();
        }
    }

    @Override
    protected void onPause() {
        super.onPause();
        visible = false;
        camara.disableView(); // detiene la cámara y espera a que termine el fotograma en curso
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        camara.disableView();
        procesador.close(); // libera la memoria nativa (búferes del eco y UMat)
    }

    @Override
    protected void onSaveInstanceState(Bundle estado) {
        super.onSaveInstanceState(estado);
        estado.putIntArray("parametros", parametros);
    }

    @Override
    protected List<? extends CameraBridgeViewBase> getCameraViewList() {
        return Collections.singletonList(camara);
    }

    @Override
    public void onCameraViewStarted(int ancho, int alto) {
        salida = new Mat(alto, ancho, CvType.CV_8UC4);
        inicioVentana = 0;
        try {
            boolean nuevo = !archivoRegistro.exists();
            PrintWriter r = new PrintWriter(new FileWriter(archivoRegistro, true));
            if (nuevo) {
                r.println("t_s,pipeline,modo,vista,ancho,alto,fps_pantalla,entrada_ms,subida_ms,nucleo_ms,bajada_ms,"
                        + "vista_ms,nativo_ms,jni_ms,extremo_a_extremo_ms,ram_mb,ram_pico_mb,estado_termico,"
                        + "margen_termico,bateria_c,cpu_nucleo_pct,cpu_total_pct,nucleos");
            }
            registro = r;
        } catch (IOException e) {
            Log.e(TAG, "No se pudo abrir el registro", e);
        }
    }

    @Override
    public void onCameraViewStopped() {
        // Se llama después de detener el hilo de la cámara: nada más usa estos objetos.
        if (salida != null) {
            salida.release();
        }
        if (registro != null) {
            registro.close();
            registro = null;
        }
        ventana.clear();
    }

    @Override
    public Mat onCameraFrame(CameraBridgeViewBase.CvCameraViewFrame fotograma) {
        Mat rgba = fotograma.rgba();
        Mat destino = salida;
        if (destino == null) {
            return rgba;
        }
        long t0 = System.nanoTime();
        double[] t;
        try {
            t = procesador.procesar(rgba, destino, parametros);
        } catch (RuntimeException e) { // p. ej. un fotograma inválido: se avisa y se muestra el original
            Log.e(TAG, "Error al procesar", e);
            runOnUiThread(() -> metricas.setText("Error en la capa nativa: " + e.getMessage()));
            return rgba;
        }
        long ahora = System.nanoTime();
        procesados++;
        ventana.add(new double[]{t[0], t[1], t[2], t[3], t[4], t[5], (ahora - t0) / 1e6, camara.ultimoMs, t[6]});
        if (inicioSesion == 0) {
            inicioSesion = ahora;
        }
        if (inicioVentana == 0) {
            inicioVentana = ahora;
            cpuVentana = Process.getElapsedCpuTime();
        } else if (ahora - inicioVentana >= 1_000_000_000L) {
            resumirVentana(ahora, rgba.cols(), rgba.rows());
        }
        return destino;
    }

    // Medianas de la última ventana de ~1 s: se muestran y se agregan al registro.
    private void resumirVentana(long ahora, int ancho, int alto) {
        int n = ventana.size();
        double[] m = new double[8];
        double[] columna = new double[n];
        for (int j = 0; j < m.length; j++) {
            for (int i = 0; i < n; i++) {
                columna[i] = ventana.get(i)[j];
            }
            Arrays.sort(columna);
            m[j] = n % 2 == 1 ? columna[n / 2] : (columna[n / 2 - 1] + columna[n / 2]) / 2;
        }
        boolean openCLActivo = ventana.get(n - 1)[8] > 0;
        double fps = n / ((ahora - inicioVentana) / 1e9);
        long cpu = Process.getElapsedCpuTime();
        double[] uso = porcentajeCPU(cpu - cpuVentana, (ahora - inicioVentana) / 1e6, NUCLEOS);
        cpuNucleoPct = uso[0];
        cpuVentana = cpu;
        ventana.clear();
        inicioVentana = ahora;

        int[] p = parametros;
        String pipeline = p[Procesador.MODO] == 1 ? "CPU (siluetas)" : p[Procesador.OPENCL] == 0 ? "CPU (Mat)"
                : openCLActivo ? "OpenCL (UMat)" : "UMat sin OpenCL (CPU)";
        double ram = Procesador.memoriaMB(false), pico = Procesador.memoriaMB(true);
        int termico = -1;
        float margen = Float.NaN;
        PowerManager energia = getSystemService(PowerManager.class);
        if (Build.VERSION.SDK_INT >= 29) {
            termico = energia.getCurrentThermalStatus();
        }
        if (Build.VERSION.SDK_INT >= 30) {
            margen = energia.getThermalHeadroom(0); // 1,0 = umbral de estrangulamiento; NaN si no lo informa
        }
        double bateria = temperaturaBateria();

        PrintWriter r = registro;
        if (r != null) {
            r.println(String.format(Locale.US, "%.1f,%s,%d,%d,%d,%d,%.2f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,"
                            + "%.1f,%.1f,%d,%.3f,%.1f,%.1f,%.1f,%d", (ahora - inicioSesion) / 1e9, pipeline,
                    p[Procesador.MODO], p[Procesador.VISTA], ancho, alto, fps, m[0], m[1], m[2], m[3], m[4], m[5], m[6],
                    m[7], ram, pico, termico, margen, bateria, uso[0], uso[1], NUCLEOS));
            r.flush();
        }
        String texto = String.format(Locale.getDefault(),
                "%s | %dx%d | %.1f FPS en pantalla\n"
                        + "nativo: entrada %.1f + subida %.1f + núcleo %.1f + bajada %.1f + vista %.1f = %.1f ms\n"
                        + "JNI %.1f ms | extremo a extremo %.1f ms\n"
                        + "CPU del proceso: %.0f %% de un núcleo = %.0f %% de los %d núcleos\n"
                        + "RAM %.0f MB (pico %.0f) | térmico: %s%s | batería %.1f °C\n"
                        + "OpenCL: %s",
                pipeline, ancho, alto, fps, m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], uso[0], uso[1], NUCLEOS,
                ram, pico, termico >= 0 && termico < TERMICO.length ? TERMICO[termico] : "no disponible",
                Float.isNaN(margen) ? "" : String.format(Locale.getDefault(), " (margen %.2f)", margen), bateria,
                dispositivoOpenCL);
        if (p[Procesador.OPENCL] == 1 && p[Procesador.MODO] == 0 && p[Procesador.MEDIANA] > 5) {
            texto += "\nMediana > 5: OpenCV no tiene versión OpenCL, esa etapa se ejecuta en la CPU";
        }
        String mostrado = texto;
        runOnUiThread(() -> metricas.setText(mostrado));
    }

    /**
     * Uso de CPU del proceso en una ventana: tiempo de CPU de todos sus hilos (usuario + sistema, de
     * Process.getElapsedCpuTime) dividido por el tiempo real. Devuelve {% de un núcleo, % del total de núcleos}:
     * 100 % de un núcleo = un núcleo ocupado todo el tiempo (con varios hilos puede pasar de 100); el % del total
     * divide por todos los núcleos. En un SoC big.LITTLE los núcleos no son iguales: el % del total es aproximado.
     */
    static double[] porcentajeCPU(long cpuMs, double realMs, int nucleos) {
        double deUnNucleo = realMs > 0 ? 100.0 * cpuMs / realMs : 0;
        return new double[]{deUnNucleo, deUnNucleo / Math.max(1, nucleos)};
    }

    private double temperaturaBateria() {
        try {
            Intent b = registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            return b == null ? Double.NaN : b.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, 0) / 10.0;
        } catch (RuntimeException e) {
            return Double.NaN;
        }
    }

    // ---------- Controles: los mismos parámetros y rangos que los trackbars del escritorio ----------

    private void construirControles(LinearLayout panel) {
        opciones(panel, Procesador.MODO, "Modo", "Eco + boceto", "Siluetas (interciclo)");
        opciones(panel, Procesador.VISTA, "Vista", "Estelas", "Original", "Original | Estelas", "Etapas del boceto");
        interruptorOpenCL = interruptor(panel, Procesador.OPENCL, "OpenCL (GPU)");
        interruptorOpenCL.setEnabled(false); // hasta comprobar que hay un dispositivo
        textoOpenCL = texto(panel, "OpenCL: comprobando…");
        interruptor(panel, Procesador.EFECTO, "Efecto");
        interruptor(panel, Procesador.BOCETO, "Boceto (estela de bocetos)");
        deslizador(panel, Procesador.CAPAS, "Capas N", 1, 9, 1);
        deslizador(panel, Procesador.SEPARACION, "Separación Δ (fotogramas)", 1, 10, 1);
        deslizador(panel, Procesador.PESO, "Peso del fotograma actual (%)", 0, 100, 1);
        deslizador(panel, Procesador.KERNEL, "Kernel DoG k", 3, 31, 2);
        deslizador(panel, Procesador.PESO_DOG, "Peso del kernel DoG g x 10 (10 = 1,0)", 1, 50, 1);
        deslizador(panel, Procesador.CLAHE, "1 CLAHE, límite x10 (0 = sin filtro)", 0, 40, 1);
        deslizador(panel, Procesador.MEDIANA, "2 Mediana (1 = sin filtro)", 1, 15, 2);
        deslizador(panel, Procesador.BILATERAL, "3 Bilateral d (0 = sin filtro)", 0, 25, 1);
        deslizador(panel, Procesador.MORFOLOGIA, "4 Dilatación del trazo (1 = sin filtro)", 1, 15, 2);
        deslizador(panel, Procesador.TRAZO, "Umbral del trazo τ", 0, 50, 1);
        deslizador(panel, Procesador.COLOR, "Color bajo el trazo (%)", 0, 100, 1);
        boton(panel, "Recapturar fondo (siluetas)",
                v -> fijar(Procesador.FONDO, parametros[Procesador.FONDO] + 1));
        boton(panel, "Benchmark CPU vs OpenCL", this::iniciarBenchmark);
    }

    private void fijar(int indice, int valor) {
        int[] p = parametros.clone();
        p[indice] = valor;
        parametros = p;
    }

    private TextView texto(LinearLayout panel, String contenido) {
        TextView t = new TextView(this);
        t.setText(contenido);
        t.setTextColor(Color.WHITE);
        t.setPadding(0, 12, 0, 0);
        panel.addView(t);
        return t;
    }

    private void deslizador(LinearLayout panel, int indice, String nombre, int minimo, int maximo, int paso) {
        TextView etiqueta = texto(panel, nombre + ": " + parametros[indice]);
        SeekBar barra = new SeekBar(this);
        barra.setContentDescription(nombre);
        barra.setMax((maximo - minimo) / paso);
        barra.setProgress((parametros[indice] - minimo) / paso);
        barra.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar b, int progreso, boolean usuario) {
                int valor = minimo + progreso * paso;
                fijar(indice, valor);
                etiqueta.setText(nombre + ": " + valor);
            }

            @Override
            public void onStartTrackingTouch(SeekBar b) {
            }

            @Override
            public void onStopTrackingTouch(SeekBar b) {
            }
        });
        panel.addView(barra);
    }

    private Switch interruptor(LinearLayout panel, int indice, String nombre) {
        Switch s = new Switch(this);
        s.setText(nombre);
        s.setTextColor(Color.WHITE);
        s.setChecked(parametros[indice] != 0);
        s.setOnCheckedChangeListener((b, activo) -> fijar(indice, activo ? 1 : 0));
        panel.addView(s);
        return s;
    }

    private void opciones(LinearLayout panel, int indice, String nombre, String... textos) {
        texto(panel, nombre);
        RadioGroup grupo = new RadioGroup(this);
        for (int i = 0; i < textos.length; i++) {
            RadioButton r = new RadioButton(this);
            r.setId(View.generateViewId());
            r.setText(textos[i]);
            r.setTextColor(Color.WHITE);
            int valor = i;
            r.setOnClickListener(v -> fijar(indice, valor));
            grupo.addView(r);
            if (i == parametros[indice]) {
                grupo.check(r.getId());
            }
        }
        panel.addView(grupo);
    }

    private void boton(LinearLayout panel, String nombre, View.OnClickListener accion) {
        Button b = new Button(this);
        b.setText(nombre);
        b.setOnClickListener(accion);
        panel.addView(b);
    }

    // ---------- Benchmark: la cámara se detiene para que la app no compita con la medición ----------

    private void iniciarBenchmark(View boton) {
        boton.setEnabled(false);
        enBenchmark = true;
        camara.disableView();
        String antes = estadoTermico();
        mostrarInforme("Benchmark en curso: calentamiento separado y mediciones (1 a 3 minutos).\n"
                + "No cierre la app. Toque este panel para ocultarlo.");
        File carpeta = new File(getExternalFilesDir(null), "benchmark_" + marca());
        new Thread(() -> {
            String texto;
            try {
                if (!carpeta.mkdirs()) {
                    throw new IllegalStateException("no se pudo crear " + carpeta);
                }
                texto = procesador.benchmark(carpeta.getAbsolutePath(), 100) + "\nEstado térmico al empezar: "
                        + antes + "\nEstado térmico al terminar: " + estadoTermico() + "\nArchivos: " + carpeta;
            } catch (RuntimeException e) {
                Log.e(TAG, "Benchmark", e);
                texto = "El benchmark no se pudo completar: " + e.getMessage();
            }
            String resultado = texto;
            runOnUiThread(() -> {
                enBenchmark = false;
                boton.setEnabled(true);
                mostrarInforme(resultado);
                if (visible) {
                    camara.enableView();
                }
            });
        }, "benchmark").start();
    }

    private String estadoTermico() {
        PowerManager energia = getSystemService(PowerManager.class);
        String s = Build.VERSION.SDK_INT >= 29 ? "estado " + energia.getCurrentThermalStatus() : "estado no disponible";
        return s + String.format(Locale.getDefault(), ", batería %.1f °C", temperaturaBateria());
    }

    private void mostrarInforme(String texto) {
        informe.setText(texto);
        panelInforme.setVisibility(View.VISIBLE);
    }

    private static String marca() {
        return new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date());
    }
}
