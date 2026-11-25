package ups.giiata.estelas;

import android.Manifest;
import android.app.AlertDialog;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.Insets;
import android.hardware.camera2.CameraAccessException;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraManager;
import android.net.Uri;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.os.Process;
import android.provider.Settings;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;
import android.window.OnBackInvokedCallback;
import android.window.OnBackInvokedDispatcher;

import org.opencv.android.CameraActivity;
import org.opencv.android.CameraBridgeViewBase;
import org.opencv.core.Core;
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
 * Eco Boceto: interfaz de la app (cámara, controles y métricas). No procesa imágenes: cada fotograma va a la capa
 * nativa (Procesador -> C++), que usa el mismo núcleo EcoBoceto del escritorio.
 * La cámara entrega los fotogramas en su propio hilo (onCameraFrame): el procesamiento nunca ocupa el hilo principal.
 * La pantalla principal muestra solo el efecto y sus controles básicos; todo lo técnico va en el panel avanzado.
 */
public class MainActivity extends CameraActivity implements CameraBridgeViewBase.CvCameraViewListener2 {
    private static final String TAG = "Estelas";
    private static final String[] TERMICO = {"ninguno", "leve", "moderado", "severo", "crítico", "emergencia",
            "apagado"};
    static final int VISTA_ESTELAS = 0, VISTA_ORIGINAL = 1; // índices de la vista, como en ProcesadorAndroid.hpp
    private static final String AYUDA = "1. Concede el permiso de cámara cuando la app lo pida.\n"
            + "2. Apoya el teléfono en un lugar estable: un soporte o una superficie.\n"
            + "3. Colócate frente a la cámara, a uno o dos metros.\n"
            + "4. Muévete: lo que se mueve deja estelas dibujadas a lápiz.\n"
            + "5. Ajusta la cantidad de estelas con la barra inferior.\n"
            + "6. Toca «Original» para ver la imagen sin efecto y «Eco Boceto» para volver.\n"
            + "7. El icono de ajustes abre las opciones avanzadas: modos, vistas, filtros, kernel DoG, CPU/OpenCL, "
            + "benchmark y rendimiento.\n\n"
            + "Con la cámara fija, solo lo que se mueve deja estela. Si mueves el teléfono, también el fondo deja "
            + "estelas.\n"
            + "El efecto no reconoce personas: dibuja los bordes de todo lo que cambia entre fotogramas.\n"
            + "↺ vuelve al preset validado: 4 estelas (5 capas), separación de 2 fotogramas, 20 % de peso para el "
            + "fotograma actual y kernel DoG con peso 1,0.\n"
            + "El botón de cámara, junto a ↺, alterna la trasera y la frontal; la frontal se ve en espejo, como un selfie.";

    VistaCamara camara; // visible en el paquete: las pruebas detienen la cámara con la actividad abierta
    volatile Procesador procesador; // visible en el paquete: las pruebas comprueban que el cambio de cámara lo renueva
    volatile int[] parametros; // la interfaz reemplaza el arreglo en cada cambio; la cámara lee el último
    volatile Mat salida; // parametros y salida son visibles en el paquete para las pruebas de ciclo de vida
    int[] preset; // Eco Boceto validado: lo que se ve al abrir y lo que restablece el botón ↺
    AlertDialog ayuda; // visible en el paquete para las pruebas de la interfaz
    private TextView metricas, informe, textoOpenCL, rendimiento, enDirecto, mensaje, etiquetaEstelas;
    private View panel, panelInforme;
    private SeekBar barraEstelas;
    private RadioGroup selectorVista;
    private Switch interruptorOpenCL;
    private final List<Runnable> sincronizar = new ArrayList<>(); // pone cada control avanzado en su valor actual
    private volatile boolean visible, enBenchmark;
    private volatile String dispositivoOpenCL = "comprobando…";
    volatile int procesados; // fotogramas procesados sin error (lo leen las pruebas de ciclo de vida)
    private volatile long ultimoFotograma; // nanoTime del último fotograma procesado: enciende «EN DIRECTO»
    private Object atras; // OnBackInvokedCallback (Android 13+), registrado solo mientras hay una capa abierta
    volatile boolean frontal; // cámara elegida (false = trasera); se guarda al recrear la actividad
    private boolean cambiando; // evita dobles pulsaciones mientras la cámara se reinicia
    private View botonCamara, avisoCamara;
    // Vigilancia de la cámara (hilo principal). Sin fotogramas en ESPERA_CAMARA_NS se prueba una vez la otra cámara.
    static final long ESPERA_CAMARA_NS = 8_000_000_000L; // un cambio tarda ~4 s en el Galaxy A56
    volatile long ultimaLlegada; // nanoTime del último fotograma que entregó la cámara, se procese bien o no
    long camaraDesde; // nanoTime en que se pidió la cámara; 0 = sin vigilancia. Ambos visibles para las pruebas
    private boolean recuperando; // ya se probó la otra cámara y todavía no llega imagen: no se reintenta

    // Ventana de ~1 s: sus medianas se muestran y se agregan a registro_*.csv (evolución bajo carga prolongada).
    private final ArrayList<double[]> ventana = new ArrayList<>();
    private volatile long inicioVentana;
    private long cpuVentana; // ms de CPU del proceso (todos sus hilos) al empezar la ventana
    volatile double cpuNucleoPct; // último % de CPU de un núcleo (lo leen las pruebas de ciclo de vida)
    private static final int NUCLEOS = Runtime.getRuntime().availableProcessors();
    private long inicioSesion;
    private File archivoRegistro;
    private volatile PrintWriter registro;

    // Cada 0,5 s: «EN DIRECTO» solo si de verdad llegaron y se procesaron fotogramas en el último 1,5 s.
    private final Runnable latido = new Runnable() {
        @Override
        public void run() {
            long ultimo = ultimoFotograma;
            boolean vivo = visible && ultimo != 0 && System.nanoTime() - ultimo < 1_500_000_000L;
            enDirecto.setVisibility(vivo ? View.VISIBLE : View.GONE);
            boolean permiso = checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED;
            mostrarEstadoPermiso(permiso);
            vigilarCamara(permiso);
            enDirecto.postDelayed(this, 500);
        }
    };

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
        preset = presetEcoBoceto(procesador.parametros());
        int[] guardados = estado == null ? null : estado.getIntArray("parametros");
        parametros = guardados != null && guardados.length == Procesador.N_PARAMETROS ? guardados : preset.clone();

        camara = findViewById(R.id.camara);
        camara.setCvCameraViewListener(this);
        camara.setMaxFrameSize(640, 480); // resolución de referencia del benchmark del escritorio
        // OpenCV elige la cámara por su orientación (LENS_FACING), no por un número: sirve en cualquier teléfono.
        boolean[] camaras = camarasDisponibles();
        frontal = estado != null && estado.getBoolean("camaraFrontal") && camaras[1] || !camaras[0] && camaras[1];
        camara.setCameraIndex(frontal ? CameraBridgeViewBase.CAMERA_ID_FRONT : CameraBridgeViewBase.CAMERA_ID_BACK);
        botonCamara = findViewById(R.id.botonCamara);
        botonCamara.setVisibility(camaras[0] && camaras[1] ? View.VISIBLE : View.GONE); // con una sola cámara no hay qué alternar
        botonCamara.setOnClickListener(v -> cambiarCamara());
        avisoCamara = findViewById(R.id.avisoCamara);
        metricas = findViewById(R.id.metricas);
        informe = findViewById(R.id.informe);
        panelInforme = findViewById(R.id.panelInforme);
        panelInforme.setOnClickListener(v -> capa(panelInforme, false));
        rendimiento = findViewById(R.id.rendimiento);
        enDirecto = findViewById(R.id.enDirecto);
        mensaje = findViewById(R.id.mensaje);
        mensaje.setOnClickListener(v -> startActivity(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
                Uri.fromParts("package", getPackageName(), null))));
        panel = findViewById(R.id.panel);
        findViewById(R.id.botonAjustes).setOnClickListener(v -> capa(panel, panel.getVisibility() != View.VISIBLE));
        findViewById(R.id.botonCerrarPanel).setOnClickListener(v -> capa(panel, false));
        rendimiento.setOnClickListener(v -> { // el detalle del rendimiento está al final del panel
            capa(panel, true);
            panel.post(() -> ((ScrollView) panel).fullScroll(View.FOCUS_DOWN));
        });
        findViewById(R.id.botonAyuda).setOnClickListener(v -> mostrarAyuda());
        findViewById(R.id.botonRestablecer).setOnClickListener(v -> restablecer());
        construirBarraPrincipal();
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

    /** Preset validado: el de la capa nativa con N = 5, Δ = 2, α = 20 % y g = 1,0, en modo eco con boceto. */
    static int[] presetEcoBoceto(int[] base) {
        int[] p = base.clone();
        p[Procesador.CAPAS] = 5;
        p[Procesador.SEPARACION] = 2;
        p[Procesador.PESO] = 20;
        p[Procesador.PESO_DOG] = 10;
        p[Procesador.MODO] = 0;
        p[Procesador.VISTA] = VISTA_ESTELAS;
        p[Procesador.EFECTO] = 1;
        p[Procesador.BOCETO] = 1;
        return p;
    }

    // Panel avanzado: a la derecha en horizontal y abajo (60 % del alto) en vertical. Al girar, la actividad no se
    // recrea (configChanges en el manifiesto), así que se reacomoda aquí.
    private void acomodar(Configuration configuracion) {
        boolean horizontal = configuracion.orientation == Configuration.ORIENTATION_LANDSCAPE;
        float dp = getResources().getDisplayMetrics().density;
        panel.setLayoutParams(horizontal
                ? new FrameLayout.LayoutParams((int) (360 * dp), MATCH_PARENT, Gravity.END)
                : new FrameLayout.LayoutParams(MATCH_PARENT,
                (int) (0.6f * getResources().getDisplayMetrics().heightPixels), Gravity.BOTTOM));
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
        enDirecto.removeCallbacks(latido);
        enDirecto.post(latido);
        recuperando = false; // al volver a primer plano la cámara tiene otra oportunidad
        avisoCamara.setVisibility(View.GONE);
        if (!enBenchmark) {
            encenderCamara();
        }
    }

    private void encenderCamara() {
        camaraDesde = System.nanoTime(); // la espera de la vigilancia cuenta desde aquí
        camara.enableView();
    }

    @Override
    protected void onPause() {
        super.onPause();
        visible = false;
        enDirecto.removeCallbacks(latido); // la vigilancia va en el latido: se cancela cualquier recuperación pendiente
        enDirecto.setVisibility(View.GONE);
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
        estado.putBoolean("camaraFrontal", frontal);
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
                        + "margen_termico,bateria_c,cpu_nucleo_pct,cpu_total_pct,nucleos,camara");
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
        ultimaLlegada = System.nanoTime(); // la cámara funciona aunque la capa nativa falle con este fotograma
        Mat rgba = fotograma.rgba();
        if (frontal) {
            Core.flip(rgba, rgba, 1); // espejo de la frontal, como un selfie: OpenCV solo la rota, no la invierte
        }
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
            runOnUiThread(() -> {
                metricas.setText("Error en la capa nativa: " + e.getMessage());
                rendimiento.setText("Error en la capa nativa");
            });
            return rgba;
        }
        long ahora = System.nanoTime();
        procesados++;
        ultimoFotograma = ahora;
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
        // Indicador compacto: el backend que de verdad procesó, y si difiere del pedido, ambos.
        String backend = p[Procesador.MODO] == 1 ? "CPU · siluetas" : p[Procesador.OPENCL] == 0 ? "CPU"
                : openCLActivo ? "OpenCL" : "CPU (OpenCL pedido, no disponible)";
        String chip = String.format(Locale.getDefault(), "%.0f FPS · %s", fps, backend);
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
                            + "%.1f,%.1f,%d,%.3f,%.1f,%.1f,%.1f,%d,%s", (ahora - inicioSesion) / 1e9, pipeline,
                    p[Procesador.MODO], p[Procesador.VISTA], ancho, alto, fps, m[0], m[1], m[2], m[3], m[4], m[5], m[6],
                    m[7], ram, pico, termico, margen, bateria, uso[0], uso[1], NUCLEOS, frontal ? "frontal" : "trasera"));
            r.flush();
        }
        String texto = String.format(Locale.getDefault(),
                "%s | cámara %s | %dx%d | %.1f FPS en pantalla\n"
                        + "nativo: entrada %.1f + subida %.1f + núcleo %.1f + bajada %.1f + vista %.1f = %.1f ms\n"
                        + "JNI %.1f ms | extremo a extremo %.1f ms\n"
                        + "CPU del proceso: %.0f %% de un núcleo = %.0f %% de los %d núcleos\n"
                        + "RAM %.0f MB (pico %.0f) | térmico: %s%s | batería %.1f °C\n"
                        + "OpenCL: %s",
                pipeline, frontal ? "frontal" : "trasera", ancho, alto, fps, m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], uso[0], uso[1], NUCLEOS,
                ram, pico, termico >= 0 && termico < TERMICO.length ? TERMICO[termico] : "no disponible",
                Float.isNaN(margen) ? "" : String.format(Locale.getDefault(), " (margen %.2f)", margen), bateria,
                dispositivoOpenCL);
        if (p[Procesador.OPENCL] == 1 && p[Procesador.MODO] == 0 && p[Procesador.MEDIANA] > 5) {
            texto += "\nMediana > 5: OpenCV no tiene versión OpenCL, esa etapa se ejecuta en la CPU";
        }
        String mostrado = texto;
        runOnUiThread(() -> {
            metricas.setText(mostrado);
            rendimiento.setText(chip);
        });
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

    // ---------- Pantalla principal: Original / Eco Boceto, cantidad de estelas, restablecer y ayuda ----------

    private void construirBarraPrincipal() {
        selectorVista = findViewById(R.id.selectorVista);
        etiquetaEstelas = findViewById(R.id.etiquetaEstelas);
        barraEstelas = findViewById(R.id.barraEstelas);
        findViewById(R.id.opcionOriginal).setOnClickListener(v -> {
            fijar(Procesador.VISTA, VISTA_ORIGINAL);
            refrescar();
        });
        findViewById(R.id.opcionEcoBoceto).setOnClickListener(v -> {
            int[] p = parametros.clone();
            p[Procesador.MODO] = 0;
            p[Procesador.VISTA] = VISTA_ESTELAS;
            p[Procesador.EFECTO] = 1;
            p[Procesador.BOCETO] = 1;
            parametros = p;
            refrescar();
        });
        barraEstelas.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar b, int estelas, boolean usuario) {
                fijar(Procesador.CAPAS, estelas + 1); // N capas = el fotograma actual + sus estelas
                etiquetaEstelas.setText("Estelas: " + estelas);
                if (usuario) {
                    refrescar();
                }
            }

            @Override
            public void onStartTrackingTouch(SeekBar b) {
            }

            @Override
            public void onStopTrackingTouch(SeekBar b) {
            }
        });
        sincronizarBarra();
    }

    // La barra principal refleja los parámetros: «Eco Boceto» solo si es de verdad el eco con boceto; con otra vista
    // u otro modo elegidos en el panel avanzado, el selector queda sin opción marcada.
    private void sincronizarBarra() {
        int[] p = parametros;
        barraEstelas.setProgress(p[Procesador.CAPAS] - 1);
        etiquetaEstelas.setText("Estelas: " + (p[Procesador.CAPAS] - 1));
        boolean ecoBoceto = p[Procesador.MODO] == 0 && p[Procesador.VISTA] == VISTA_ESTELAS
                && p[Procesador.EFECTO] == 1 && p[Procesador.BOCETO] == 1;
        selectorVista.check(p[Procesador.VISTA] == VISTA_ORIGINAL ? R.id.opcionOriginal
                : ecoBoceto ? R.id.opcionEcoBoceto : -1);
    }

    private void refrescar() {
        for (Runnable r : sincronizar) {
            r.run();
        }
        sincronizarBarra();
    }

    private void restablecer() {
        int[] p = preset.clone();
        p[Procesador.OPENCL] = parametros[Procesador.OPENCL]; // el backend lo elige quien usa la app
        p[Procesador.FONDO] = parametros[Procesador.FONDO];   // cambiarlo dispararía una recaptura del fondo
        parametros = p;
        refrescar();
        Toast.makeText(this, "Preset Eco Boceto restablecido", Toast.LENGTH_SHORT).show();
    }

    /** {hay trasera, hay frontal}, según Camera2. Si no se puede consultar, se asume solo la trasera. */
    private boolean[] camarasDisponibles() {
        boolean[] hay = new boolean[2];
        try {
            CameraManager gestor = getSystemService(CameraManager.class);
            for (String id : gestor.getCameraIdList()) {
                Integer lado = gestor.getCameraCharacteristics(id).get(CameraCharacteristics.LENS_FACING);
                hay[0] |= lado != null && lado == CameraCharacteristics.LENS_FACING_BACK;
                hay[1] |= lado != null && lado == CameraCharacteristics.LENS_FACING_FRONT;
            }
        } catch (CameraAccessException | RuntimeException e) {
            Log.e(TAG, "No se pudo consultar las cámaras", e);
            hay[0] = true;
        }
        return hay;
    }

    // Con la cámara detenida (sin fotograma en curso) se renueva el procesador nativo: el historial del eco empieza
    // vacío y no mezcla estelas de las dos cámaras. Los parámetros siguen en Java y no cambian.
    void cambiarCamara() {
        cambiarCamara(false);
    }

    private void cambiarCamara(boolean porFallo) {
        if (cambiando || enBenchmark) {
            return;
        }
        cambiando = true;
        botonCamara.setEnabled(false);
        enDirecto.setVisibility(View.GONE);
        camara.disableView(); // espera a que el hilo de la cámara termine el fotograma en curso
        ultimoFotograma = 0; // ya sin hilo de cámara: «EN DIRECTO» vuelve solo con fotogramas de la cámara nueva
        Procesador viejo = procesador;
        procesador = new Procesador();
        viejo.close();
        frontal = !frontal;
        camara.setCameraIndex(frontal ? CameraBridgeViewBase.CAMERA_ID_FRONT : CameraBridgeViewBase.CAMERA_ID_BACK);
        if (visible) {
            encenderCamara();
        }
        String texto = frontal ? "Cámara frontal (en espejo)" : "Cámara trasera";
        if (porFallo) {
            texto = "La cámara " + (frontal ? "trasera" : "frontal") + " no envía imágenes. " + texto + ".";
        }
        Toast.makeText(this, texto, porFallo ? Toast.LENGTH_LONG : Toast.LENGTH_SHORT).show();
        botonCamara.postDelayed(() -> {
            cambiando = false;
            botonCamara.setEnabled(true);
        }, 1000);
    }

    // Cada 0,5 s desde el latido, que solo corre en primer plano. Con permiso y la cámara pedida, si no llega ningún
    // fotograma en ESPERA_CAMARA_NS se prueba una sola vez la otra cámara (tras un cambio, la anterior); si tampoco
    // responde, un aviso fijo reemplaza la pantalla negra. Sin permiso no es una avería: lo explica su propio aviso.
    void vigilarCamara(boolean permiso) {
        long ahora = System.nanoTime(), llegada = ultimaLlegada;
        if (llegada != 0 && ahora - llegada < 1_500_000_000L) { // llegan fotogramas: la cámara funciona
            recuperando = false;
            avisoCamara.setVisibility(View.GONE);
            return;
        }
        if (!permiso || camaraDesde == 0 || enBenchmark || ahora - Math.max(camaraDesde, llegada) < ESPERA_CAMARA_NS) {
            return;
        }
        if (botonCamara.getVisibility() == View.VISIBLE && !recuperando) { // hay otra cámara y no se ha probado
            recuperando = true;
            cambiarCamara(true);
        } else {
            camaraDesde = 0; // sin más intentos hasta volver a primer plano o cambiar de cámara a mano
            avisoCamara.setVisibility(View.VISIBLE);
        }
    }

    private void mostrarAyuda() {
        ayuda = new AlertDialog.Builder(this).setTitle("Cómo usar Eco Boceto").setMessage(AYUDA)
                .setPositiveButton("Entendido", null).show();
    }

    // ---------- Panel avanzado: los mismos parámetros y rangos que los trackbars del escritorio ----------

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
                sincronizarBarra();
            }

            @Override
            public void onStartTrackingTouch(SeekBar b) {
            }

            @Override
            public void onStopTrackingTouch(SeekBar b) {
            }
        });
        panel.addView(barra);
        sincronizar.add(() -> barra.setProgress((parametros[indice] - minimo) / paso));
    }

    private Switch interruptor(LinearLayout panel, int indice, String nombre) {
        Switch s = new Switch(this);
        s.setText(nombre);
        s.setTextColor(Color.WHITE);
        s.setChecked(parametros[indice] != 0);
        s.setOnCheckedChangeListener((b, activo) -> {
            fijar(indice, activo ? 1 : 0);
            sincronizarBarra();
        });
        panel.addView(s);
        sincronizar.add(() -> s.setChecked(parametros[indice] != 0));
        return s;
    }

    private void opciones(LinearLayout panel, int indice, String nombre, String... textos) {
        texto(panel, nombre);
        RadioGroup grupo = new RadioGroup(this);
        int[] ids = new int[textos.length];
        for (int i = 0; i < textos.length; i++) {
            RadioButton r = new RadioButton(this);
            ids[i] = View.generateViewId();
            r.setId(ids[i]);
            r.setSaveEnabled(false); // la opción marcada sale de parametros, no del estado de la vista
            r.setText(textos[i]);
            r.setTextColor(Color.WHITE);
            int valor = i;
            r.setOnClickListener(v -> {
                fijar(indice, valor);
                sincronizarBarra();
            });
            grupo.addView(r);
        }
        panel.addView(grupo);
        Runnable marcar = () -> grupo.check(ids[Math.max(0, Math.min(ids.length - 1, parametros[indice]))]);
        marcar.run();
        sincronizar.add(marcar);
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
                    encenderCamara();
                }
            });
        }, "benchmark").start();
    }

    private String estadoTermico() {
        PowerManager energia = getSystemService(PowerManager.class);
        String s = Build.VERSION.SDK_INT >= 29 ? "estado " + energia.getCurrentThermalStatus() : "estado no disponible";
        return s + String.format(Locale.getDefault(), ", batería %.1f °C", temperaturaBateria());
    }

    void mostrarInforme(String texto) { // queda encima del panel: Atrás lo cierra primero
        informe.setText(texto);
        capa(panelInforme, true);
    }

    // ---------- Atrás y permiso ----------

    // Muestra u oculta el panel o el informe. Atrás los cierra antes de salir de la app: desde Android 13 (y por
    // defecto con targetSdk 36+) Atrás llega por OnBackInvokedDispatcher, así que el callback se registra solo
    // mientras hay algo que cerrar; sin nada abierto, el sistema hace lo de siempre.
    private void capa(View v, boolean visible) {
        v.setVisibility(visible ? View.VISIBLE : View.GONE);
        boolean abierta = panel.getVisibility() == View.VISIBLE || panelInforme.getVisibility() == View.VISIBLE;
        if (Build.VERSION.SDK_INT >= 33 && abierta != (atras != null)) {
            OnBackInvokedDispatcher despachador = getOnBackInvokedDispatcher();
            if (abierta) {
                OnBackInvokedCallback c = this::cerrarCapa;
                despachador.registerOnBackInvokedCallback(OnBackInvokedDispatcher.PRIORITY_DEFAULT, c);
                atras = c;
            } else {
                despachador.unregisterOnBackInvokedCallback((OnBackInvokedCallback) atras);
                atras = null;
            }
        }
    }

    /** Cierra la capa de arriba (primero el informe, luego el panel). false si no había ninguna abierta. */
    boolean cerrarCapa() {
        View arriba = panelInforme.getVisibility() == View.VISIBLE ? panelInforme
                : panel.getVisibility() == View.VISIBLE ? panel : null;
        if (arriba == null) {
            return false;
        }
        capa(arriba, false);
        return true;
    }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed() { // Android 12 o anterior
        if (!cerrarCapa()) {
            super.onBackPressed();
        }
    }

    // Sin permiso no llega ningún fotograma: el aviso explica cómo recuperarlo y, al tocarlo, abre los permisos.
    void mostrarEstadoPermiso(boolean concedido) {
        mensaje.setVisibility(concedido ? View.GONE : View.VISIBLE);
    }

    private static String marca() {
        return new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date());
    }
}
