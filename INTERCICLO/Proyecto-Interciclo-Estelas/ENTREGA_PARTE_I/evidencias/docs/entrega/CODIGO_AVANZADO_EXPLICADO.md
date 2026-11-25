# Código Avanzado Explicado Línea por Línea — Eco Boceto 1.3

> **Propósito:** desmontar los **6 bloques de código más difíciles de defender** identificados en la auditoría Ponytail ULTRA para que puedas explicar cada línea con seguridad total ante el Ing. Vladimir Robles Bykbaev, sin haber tenido que refactorizar el código congelado.
> **Relación con la guía oficial:** el Factor de Ponderación Individual (0,0 a 1,0) penaliza incluir funciones no vistas en clase si el estudiante no explica su lógica subyacente. Dominar estos 6 bloques elimina ese riesgo.

---

## Bloque 1 — Patrón PIMPL, volumen invisible y EGL en `Vista3D`

**Archivos congelados:** [`Vista3D.hpp:58-61`](../../../codigo/Vista3D.hpp#L58-L61), [`Vista3D.cpp:96-143`](../../../codigo/Vista3D.cpp#L96-L143), [`Vista3D.cpp:187-206`](../../../codigo/Vista3D.cpp#L187-L206)

### Código real explicado línea por línea

```cpp
// Vista3D.hpp:58-61
private:
    struct Impl;           // (1) Declaración adelantada: el .hpp NO conoce qué contiene Impl
    unique_ptr<Impl> impl; // (2) Puntero inteligente único que libera Impl automáticamente
```

```cpp
// Vista3D.cpp:96-142
#ifdef CON_VISTA_3D
struct Vista3D::Impl{      // (3) Definición real solo dentro del .cpp: aquí sí se incluye viz.hpp
    viz::Viz3d ventana;    //     ventana VTK/OpenGL
    viz::WText letrero;    //     texto con métricas
    viz::WImage3D plano;   //     primitiva 3D para modo PLANO
    viz::Mesh malla;       //     geometría del PRISMA (24 vértices, 12 triángulos)
    // ...
};
#else
struct Vista3D::Impl{};    // (4) Si OpenCV se compiló sin viz, Impl existe vacío y compila igual
#endif

Vista3D::Vista3D(const string &nombre, Size ventana, bool fueraDePantalla){
#ifdef CON_VISTA_3D
    if(fueraDePantalla){
        setenv("VTK_DEFAULT_OPENGL_WINDOW", "vtkEGLRenderWindow", 0); // (5) Render GPU sin X11/Wayland
    }
    impl = make_unique<Impl>(nombre); // (6) Reserva Impl en heap
    // ...
    v.registerKeyboardCallback([](const viz::KeyboardEvent &e, void *dato){
        if(e.action == viz::KeyboardEvent::KEY_DOWN){
            static_cast<Impl *>(dato)->ultimaTecla = e.code; // (7) Recupera Impl* desde void* de VTK
        }
    }, impl.get()); // (8) Pasa el puntero crudo como "user data" al callback C-style de VTK
#endif
}
Vista3D::~Vista3D() = default; // (9) Destructor en el .cpp: aquí Impl es tipo completo para unique_ptr
```

```cpp
// Vista3D.cpp:187-202 (volumen invisible de giro)
if(rehacer){
    Size2d t = tamPlano(d.tamImagen);
    double r = objeto == PRISMA ? norm(Vec2d(t.width / 2, ALTO_OBJETO / 2)) : t.width / 2;
    viz::WCube volumen(Point3d(-r, -t.height / 2, -r), Point3d(r, t.height / 2, r), false);
    volumen.setRenderingProperty(viz::OPACITY, 0.0); // (10) Cubo invisible que envuelve todo el giro
    d.ventana.showWidget("volumen de giro", volumen);
    if(objeto != d.objetoCamara){
        d.ventana.setViewerPose(camaraInicial(objeto));
        d.ventana.resetCamera(); // (11) Ajusta near/far clipping planes usando ese cubo
        d.objetoCamara = objeto;
    }
}
```

- **Qué problema resuelve:** (a) aislar `<opencv2/viz.hpp>` (VTK) para que `Principal.cpp` y `tests/Pruebas.cpp` compilen incluso en equipos sin VTK; (b) permitir pruebas automáticas 3D sin abrir ventanas mediante EGL; (c) evitar que los planos de recorte *near/far* de VTK corten el plano (grosor 0) al rotar.
- **Por qué existe:** en C++ un `unique_ptr<Impl>` necesita conocer el tamaño de `Impl` al destruirse; por eso `~Vista3D() = default` está en `Vista3D.cpp` y no en `Vista3D.hpp`. El cubo invisible ensancha la caja envolvente que `resetCamera()` usa para calcular el rango de profundidad visible.
- **Qué ocurriría si se elimina:**
  - Sin `#ifdef CON_VISTA_3D` ni PIMPL, fallaría la compilación si OpenCV no tiene VTK.
  - Sin `~Vista3D() = default` en el `.cpp`, el compilador daría error de `incomplete type 'Vista3D::Impl'`.
  - Sin el cubo invisible, al girar el plano sus bordes desaparecen recortados por la cámara de VTK.
  - Sin `vtkEGLRenderWindow`, las pruebas T32–T39 fallarían en terminales sin pantalla gráfica.
- **Alternativa más sencilla:** guardar los atributos `viz::...` directamente en `class Vista3D` rodeados de `#ifdef CON_VISTA_3D` en `Vista3D.hpp`, eliminando `struct Impl` y `unique_ptr`.
- **Ejemplo mínimo independiente:**
```cpp
// En Widget.hpp:
class Widget {
    struct Impl;
    std::unique_ptr<Impl> p;
public:
    Widget();
    ~Widget(); // definido en .cpp donde Impl es completo
};
// En Widget.cpp:
struct Widget::Impl { int x = 42; };
Widget::Widget() : p(std::make_unique<Impl>()) {}
Widget::~Widget() = default;
```
- **Respuesta oral de 30 segundos:**
  > «`Vista3D` usa PIMPL —un `unique_ptr<Impl>` cuya estructura se define solo en `Vista3D.cpp`— para encapsular las cabeceras de VTK; por eso el destructor `= default` está en el `.cpp`, donde `Impl` ya está completo. Además colocamos un `WCube` con opacidad 0 que abarca el radio de giro para que `resetCamera()` calcule bien los planos de recorte y no corte el plano al rotar, y usamos EGL para correr las pruebas 3D sin servidor gráfico.»
- **Posibles repreguntas del docente:**
  - *«¿Por qué el callback de teclado recibe `void *dato`?»* → Porque `cv::viz::Viz3d::registerKeyboardCallback` es una API estilo C que recibe un puntero a función sin capturas y un `void*` de contexto (`impl.get()`).
  - *«¿No consume GPU el cubo invisible?»* → No dibuja píxeles opacos (opacidad 0) y tiene solo 12 aristas; su único fin es fijar los límites geométricos de la escena.

---

## Bloque 2 — Plantillas C++ (`EcoBocetoT<M>`), `if constexpr`, instanciación explícita y *slicing* intencional

**Archivos congelados:** [`EcoBoceto.hpp:50-72`](../../../codigo/EcoBoceto.hpp#L50-L72), [`EcoBoceto.cpp:200-216`](../../../codigo/EcoBoceto.cpp#L200-L216), [`Rendimiento.cpp:68-105`](../../../codigo/Rendimiento.cpp#L68-L105), [`Principal.cpp:489`](../../../codigo/Principal.cpp#L489), [`ProcesadorAndroid.cpp:147`](../../../codigo/android/app/src/main/cpp/ProcesadorAndroid.cpp#L147)

### Código real explicado línea por línea

```cpp
// EcoBoceto.hpp:50-51 y 71-72
template<class M>                       // (1) M será cv::Mat o cv::UMat en tiempo de compilación
class EcoBocetoT : public ParametrosEco{ // (2) Hereda los 13 parámetros comunes
    M gris, ecualizada, ...;            // (3) Cada etapa intermedia usa el mismo tipo M
    deque<M> buffer;                    // (4) En CPU el búfer vive en RAM; en OpenCL, en VRAM
};
using EcoBoceto    = EcoBocetoT<Mat>;   // (5) Alias legible para CPU
using EcoBocetoOCL = EcoBocetoT<UMat>;  // (6) Alias legible para OpenCL (T-API)
```

```cpp
// EcoBoceto.cpp:200-216
template<class M>
void EcoBocetoT<M>::marcar(int etapa){
    if(!perfilar) return;
    if constexpr(is_same_v<M, UMat>){   // (7) Decisión en tiempo de compilación (C++17)
        ocl::finish();                  // (8) Solo se compila en la versión UMat
    }
    // ...
}
template class EcoBocetoT<Mat>;         // (9) Instanciación explícita: genera el código objeto de Mat
template class EcoBocetoT<UMat>;        // (10) Instanciación explícita: genera el código objeto de UMat
```

```cpp
// Rendimiento.cpp:71-73 y ProcesadorAndroid.cpp:147
constexpr bool gpu = is_same_v<M, UMat>;       // (11) true si M es UMat, false si es Mat
EcoBocetoT<M> eco;
static_cast<ParametrosEco &>(eco) = p;         // (12) Copia SOLO la parte base ParametrosEco
```

- **Qué problema resuelve:** implementar el algoritmo del efecto **una sola vez** para CPU (`cv::Mat`) y OpenCL (`cv::UMat`), garantizando que cualquier cambio (como el peso $g$ del kernel DoG) sea idéntico en ambos pipelines.
- **Por qué existe:**
  - En C++ las definiciones de plantillas suelen ir en el `.hpp`; al poner `template class EcoBocetoT<Mat>;` y `template class EcoBocetoT<UMat>;` al final de `EcoBoceto.cpp`, mantenemos la separación `.hpp`/`.cpp` de clase sin exponer el código en la cabecera.
  - `if constexpr` elimina en compilación la llamada a `ocl::finish()` y `copyTo` de transferencia cuando `M = Mat` (cero costo en CPU).
  - `static_cast<ParametrosEco &>(gpu) = cpu` copia los 13 parámetros desde la instancia CPU hacia la GPU **sin** tocar el búfer de fotogramas (`deque<UMat>`) ni mezclar tipos `Mat`/`UMat`.
- **Qué ocurriría si se elimina:**
  - Sin la plantilla habría que duplicar las ~100 líneas de `bocetar()` y `procesar()` (riesgo alto de divergencia entre CPU y GPU).
  - Sin las líneas 215–216 (`template class ...`), el enlazador fallaría con *undefined reference* a `EcoBocetoT<Mat>::procesar`.
  - Sin `if constexpr`, la rama CPU llamaría innecesariamente a `ocl::finish()` o no compilaría al asignar `UMat` a `Mat`.
- **Alternativa más sencilla:** poner los métodos dentro de `EcoBoceto.hpp` (evitando la instanciación explícita) o añadir un método `void copiarParametros(const ParametrosEco &p)` en vez de `static_cast<ParametrosEco &>(gpu) = cpu`.
- **Ejemplo mínimo independiente:**
```cpp
struct Config { int k = 11; };
template<class M>
struct Filtro : Config {
    M ejecutar(const M &in) {
        M out;
        if constexpr (std::is_same_v<M, cv::UMat>) cv::ocl::finish();
        return out;
    }
};
template struct Filtro<cv::Mat>;
template struct Filtro<cv::UMat>;
```
- **Respuesta oral de 30 segundos:**
  > «Para cumplir la T-API sin duplicar el algoritmo, escribimos `EcoBocetoT<M>` como plantilla sobre `M = Mat` o `UMat`, instanciada explícitamente al final de `EcoBoceto.cpp`. Con `if constexpr` solo compilamos `ocl::finish()` y las copias RAM↔VRAM en la versión `UMat`. Y como `EcoBoceto` y `EcoBocetoOCL` heredan de `ParametrosEco`, `static_cast<ParametrosEco&>(gpu) = cpu` copia solo los parámetros sin tocar el historial.»
- **Posibles repreguntas del docente:**
  - *«¿Una plantilla hace más lento el código en tiempo de ejecución?»* → No; el compilador genera dos clases independientes en compilación, exactamente igual de rápidas que escribirlas a mano.
  - *«¿Por qué `cpu` y `gpu` tienen búferes separados?»* → Porque `cpu.buffer` almacena `cv::Mat` en RAM y `gpu.buffer` almacena `cv::UMat` en VRAM; al cambiar el pipeline se vacían ambos.

---

## Bloque 3 — Puente JNI seguro (`protegido<R, F>`), `jlong` y transferencia de propiedad

**Archivos congelados:** [`native-lib.cpp:19-55`](../../../codigo/android/app/src/main/cpp/native-lib.cpp#L19-L55), [`native-lib.cpp:118-146`](../../../codigo/android/app/src/main/cpp/native-lib.cpp#L118-L146), [`Procesador.java:29-61`](../../../codigo/android/app/src/main/java/ups/giiata/estelas/Procesador.java#L29-L61)

### Código real explicado línea por línea

```cpp
// native-lib.cpp:19-41
struct ErrorJava : runtime_error{     // (1) Excepción C++ que lleva el nombre de la excepción Java
    const char *clase;
    ErrorJava(const char *c, const string &mensaje) : runtime_error(mensaje), clase(c){}
};

template<class R, class F>
static R protegido(JNIEnv *env, R porDefecto, F f){ // (2) Envuelve cualquier lambda JNI f()
    const char *clase = "java/lang/RuntimeException";
    string mensaje;
    try{
        return f();                   // (3) Ejecuta la operación nativa normal
    }catch(const ErrorJava &e){       // (4) Error de validación (p. ej. IllegalArgumentException)
        clase = e.clase; mensaje = e.what();
    }catch(const cv::Exception &e){   // (5) Error interno de OpenCV (p. ej. CV_Assert)
        mensaje = "OpenCV: " + e.msg;
    }catch(const exception &e){       // (6) Cualquier otra excepción estándar C++
        mensaje = e.what();
    }
    REGISTRAR("Error en la capa nativa: %s", mensaje.c_str());
    env->ThrowNew(env->FindClass(clase), mensaje.c_str()); // (7) Señala excepción a la JVM
    return porDefecto;                // (8) Valor inocuo mientras JNI desenrolla hacia Java
}
```

```cpp
// native-lib.cpp:43-55 y 118-146
static ProcesadorAndroid &procesador(jlong h){
    if(h == 0) throw ErrorJava("java/lang/IllegalStateException", "el procesador nativo ya fue liberado");
    return *reinterpret_cast<ProcesadorAndroid *>(h); // (9) Recupera puntero C++ desde entero 64 bits
}
// En copiarRecientes:
auto *copia = new vector<Mat>();      // (10) Clona los 30 últimos fotogramas en heap
for(const Mat &f : recientes) copia->push_back(f.clone());
return reinterpret_cast<jlong>(copia);// (11) Entrega la dirección a Java temporalmente

// En benchmark:
unique_ptr<vector<Mat>> fotogramas(reinterpret_cast<vector<Mat> *>(copia)); // (12) Toma propiedad: se libera sí o sí al salir
```

- **Qué problema resuelve:** (a) impedir que una excepción C++ cruce la frontera JNI (lo que mata inmediatamente el proceso Android con `SIGABRT`); (b) mantener viva una instancia de `ProcesadorAndroid` en C++ entre llamadas de Java sin variables globales; (c) ejecutar el benchmark sobre una copia sin bloquear el `synchronized` de `Procesador`.
- **Por qué existe:** JNI solo entiende tipos primitivos y objetos Java. Un puntero C++ de 64 bits se guarda en Java como `long` (`jlong`, exactamente igual que `Mat.getNativeObjAddr()` en el tutorial del docente). `unique_ptr` en línea 134 garantiza que incluso si `benchmarkAndroid()` lanza una excepción, la memoria de los 30 fotogramas se libera sin fugas.
- **Qué ocurriría si se elimina:**
  - Sin `protegido`, pasar una matriz vacía o un arreglo de longitud errónea crashearía la app entera (fallaría `ProcesadorTest.rechazaEntradasInvalidasSinCerrarLaApp`).
  - Sin `unique_ptr` en `benchmark()`, cualquier error durante el benchmark filtraría decenas de MB en heap.
- **Alternativa más sencilla:** escribir un bloque `try { ... } catch (...)` repetido en cada una de las 8 funciones JNI (más verboso, ~+40 líneas, misma lógica).
- **Ejemplo mínimo independiente:**
```cpp
extern "C" JNIEXPORT jlong JNICALL Java_pkg_MiClase_crear(JNIEnv*, jclass) {
    return reinterpret_cast<jlong>(new int(123)); // dirección C++ -> long Java
}
extern "C" JNIEXPORT void JNICALL Java_pkg_MiClase_liberar(JNIEnv*, jclass, jlong h) {
    delete reinterpret_cast<int*>(h);             // long Java -> liberar memoria C++
}
```
- **Respuesta oral de 30 segundos:**
  > «En JNI una excepción C++ no atrapada cierra la app de golpe. `protegido` es simplemente un `try/catch` centralizado que atrapa `cv::Exception` y excepciones estándar y las reenvía a Java con `env->ThrowNew`. Para guardar el estado nativo sin variables globales devolvemos el puntero de `ProcesadorAndroid` como `jlong` —el mismo truco de `Mat.getNativeObjAddr()` del tutorial—, y en el benchmark la copia de fotogramas se envuelve en `unique_ptr` para garantizar su liberación.»
- **Posibles repreguntas del docente:**
  - *«¿Por qué `delete` en `liberar` no usa `if (h != 0)`?»* → Porque en C++ `delete nullptr` es seguro y no hace nada.
  - *«¿Se copian los píxeles del fotograma al cruzar JNI?»* → No: Java solo pasa dos enteros `jlong` (direcciones de `cv::Mat` nativos); el cruce medido cuesta $< 0{,}1\text{ ms}$.

---

## Bloque 4 — Concurrencia (`std::async`/`volatile`/`synchronized`) y consulta `nvidia-smi` (`popen` + `sscanf`)

**Archivos congelados:** [`Principal.cpp:437,548-560`](../../../codigo/Principal.cpp#L548-L560), [`Rendimiento.cpp:216-243`](../../../codigo/Rendimiento.cpp#L216-L243), [`MainActivity.java:86-109,325-338`](../../../codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L86-L109), [`Procesador.java:32-54`](../../../codigo/android/app/src/main/java/ups/giiata/estelas/Procesador.java#L32-L54)

### Código real explicado línea por línea

```cpp
// Principal.cpp:554-560 (consulta GPU sin congelar el vídeo)
if(consultaGPU.valid() && consultaGPU.wait_for(chrono::seconds(0)) == future_status::ready){
    gpu = consultaGPU.get();                               // (1) Si el hilo terminó, recoge el resultado sin bloquear
}
if(!consultaGPU.valid() && Reloj::now() >= proximaConsulta){
    consultaGPU = async(launch::async, consultarGPU);      // (2) Lanza consultarGPU() en un hilo aparte cada 1 s
    proximaConsulta = Reloj::now() + chrono::seconds(1);
}
```

```cpp
// Rendimiento.cpp:221-241 (lectura de uso y VRAM desde nvidia-smi)
FILE *tubo = popen("nvidia-smi --query-gpu=utilization.gpu,pstate,clocks.sm,pcie.link.gen.gpucurrent "
                   "--format=csv,noheader,nounits 2>/dev/null; nvidia-smi pmon -c 1 -s m 2>/dev/null", "r"); // (3)
// (3) Abre una tubería a dos consultas seguidas: estado global de la GPU y memoria por PID (incluye OpenCL + OpenGL)
while(fgets(linea, sizeof(linea), tubo)){
    if(e.uso < 0 && sscanf(linea, "%lf, P%d, %lf, %d", &uso, &pstate, &reloj, &pcie) == 4){ // (4) 1.ª línea CSV
        e.uso = uso; e.estado = format("P%d %.0f MHz PCIe gen%d", pstate, reloj, pcie);
    }else if(linea[0] != '#' && sscanf(linea, "%d %d %7s %lf", &gpu, &pid, tipo, &mb) == 4 && pid == getpid()){ // (5)
        e.memoriaMB = max(e.memoriaMB, 0.0) + mb; // (5) Suma contextos C (OpenCL) y G (OpenGL) de NUESTRO PID
    }
}
pclose(tubo);
```

```java
// MainActivity.java:86-88 y 612-616 (concurrencia Android sin locks pesados en cada fotograma)
volatile Procesador procesador;
volatile int[] parametros; // (6) La UI nunca muta el arreglo: clona, edita y reemplaza la referencia
private void fijar(int indice, int valor) {
    int[] p = parametros.clone(); // (7) Copy-on-write: el hilo de cámara siempre ve un arreglo consistente
    p[indice] = valor;
    parametros = p;               // (8) Escritura atómica visible de inmediato gracias a volatile
}
```

- **Qué problema resuelve:**
  - En escritorio: `nvidia-smi` tarda ~50 ms; llamarlo dentro del bucle de vídeo desplomaría los FPS a $< 20$. Lanzarlo con `std::async` y revisarlo con `wait_for(0)` (no bloqueante) mantiene los 72 FPS con PRIME.
  - En Android: el hilo UI modifica sliders mientras el hilo de cámara ejecuta `onCameraFrame` a 30 FPS. El patrón *copy-on-write* con `volatile int[]` evita bloqueos al leer parámetros, mientras `synchronized` en `Procesador` impide liberar C++ durante un fotograma en curso.
- **Por qué existe:** la rúbrica exige demostrar el uso real de GPU y VRAM en vivo sin sacrificar el tiempo real; `nvidia-smi pmon` se usa porque la consulta de solo cómputo no ve los contextos OpenGL de VTK.
- **Qué ocurriría si se elimina:**
  - Llamar `consultarGPU()` de forma síncrona introduciría tirones de 50 ms cada segundo.
  - Sin `synchronized` en `Procesador`, cerrar o cambiar de cámara podría ejecutar `delete` en C++ mientras `onCameraFrame` sigue dentro de `EcoBoceto::procesar` (*use-after-free*).
  - Sin `clone()` en `fijar()`, la cámara podría leer mitad de parámetros viejos y mitad nuevos.
- **Alternativa más sencilla:** en escritorio, un `std::thread` dedicado con `std::atomic` o solo consultar `nvidia-smi` en otra terminal (como en la demostración). En Android, no hay alternativa más simple que `volatile` + `synchronized` en Java puro.
- **Ejemplo mínimo independiente:**
```cpp
auto futuro = std::async(std::launch::async, []{ return 42; });
if (futuro.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
    int valor = futuro.get(); // listo sin haber bloqueado el bucle
}
```
- **Respuesta oral de 30 segundos:**
  > «En escritorio, `nvidia-smi` tarda unos 50 ms, así que lo lanzamos en segundo plano cada segundo con `std::async` y comprobamos sin bloquear (`wait_for(0)`) si ya terminó. Usamos `pmon` filtrado por `getpid()` para medir exactamente la VRAM de nuestro proceso, tanto OpenCL como OpenGL. En Android, el hilo UI reemplaza un arreglo `volatile int[]` clonado para no bloquear a la cámara, y `Procesador` usa `synchronized` para que `close()` nunca coincida con un fotograma.»
- **Posibles repreguntas del docente:**
  - *«¿Qué pasa si la PC no tiene GPU NVIDIA?»* → `popen` devuelve vacío, `e.uso` queda en `-1` y la app funciona sin mostrar el bloque de GPU.
  - *«¿Por qué `parametros` es `volatile` si `Procesador` ya es `synchronized`?»* → Porque `MainActivity` lee y asigna la referencia `parametros` fuera de `Procesador`; `volatile` garantiza visibilidad inmediata entre el hilo UI y el hilo de cámara.

---

## Bloque 5 — Cambio de cámara, Watchdog de 8 s, `saveEnabled="false"` y `OnBackInvokedDispatcher`

**Archivos congelados:** [`MainActivity.java:101-133,531-579,749-782`](../../../codigo/android/app/src/main/java/ups/giiata/estelas/MainActivity.java#L531-L579), [`activity_main.xml:2-3,150,159,173,230`](../../../codigo/android/app/src/main/res/layout/activity_main.xml#L2-L3)

### Código real explicado línea por línea

```java
// MainActivity.java:531-557 (cambio seguro de cámara)
private void cambiarCamara(boolean porFallo) {
    if (cambiando || enBenchmark) return;            // (1) Antirrebote y protección durante benchmark
    cambiando = true;
    botonCamara.setEnabled(false);
    enDirecto.setVisibility(View.GONE);
    camara.disableView();                            // (2) Detiene Camera2 y espera al fotograma en curso
    ultimoFotograma = 0;                             // (3) EN DIRECTO solo volverá con la cámara nueva
    Procesador viejo = procesador;
    procesador = new Procesador();                   // (4) Historial limpio: no mezcla estelas de ambas cámaras
    viejo.close();                                   // (5) Libera búferes C++ anteriores
    frontal = !frontal;
    camara.setCameraIndex(frontal ? CAMERA_ID_FRONT : CAMERA_ID_BACK); // (6) OpenCV selecciona por LENS_FACING
    if (visible) encenderCamara();                   // (7) Reinicia camaraDesde y abre la nueva cámara
    // ... Toast + rehabilita botón tras 1000 ms
}
```

```java
// MainActivity.java:562-579 (watchdog cada 0,5 s dentro de latido)
void vigilarCamara(boolean permiso) {
    long ahora = System.nanoTime(), llegada = ultimaLlegada;
    if (llegada != 0 && ahora - llegada < 1_500_000_000L) { // (8) Llegan frames: todo bien, borra aviso
        recuperando = false;
        avisoCamara.setVisibility(View.GONE);
        return;
    }
    if (!permiso || camaraDesde == 0 || enBenchmark
            || ahora - Math.max(camaraDesde, llegada) < ESPERA_CAMARA_NS) { // (9) Sin permiso != fallo; espera 8 s
        return;
    }
    if (botonCamara.getVisibility() == View.VISIBLE && !recuperando) { // (10) 1 único intento con la otra cámara
        recuperando = true;
        cambiarCamara(true);
    } else {
        camaraDesde = 0;                             // (11) Detiene intentos: sin bucles infinitos
        avisoCamara.setVisibility(View.VISIBLE);     // (12) Aviso fijo en vez de pantalla negra
    }
}
```

```java
// MainActivity.java:749-763 (botón Atrás compatible con Android 13–17 y Android 7–12)
private void capa(View v, boolean visible) {
    v.setVisibility(visible ? View.VISIBLE : View.GONE);
    boolean abierta = panel.getVisibility() == View.VISIBLE || panelInforme.getVisibility() == View.VISIBLE;
    if (Build.VERSION.SDK_INT >= 33 && abierta != (atras != null)) { // (13) Solo registra callback si hay capa abierta
        OnBackInvokedDispatcher despachador = getOnBackInvokedDispatcher();
        if (abierta) {
            OnBackInvokedCallback c = this::cerrarCapa;
            despachador.registerOnBackInvokedCallback(OnBackInvokedDispatcher.PRIORITY_DEFAULT, c);
            atras = c;                               // (14) Guardado como Object para evitar VerifyError en API < 33
        } else {
            despachador.unregisterOnBackInvokedCallback((OnBackInvokedCallback) atras);
            atras = null;
        }
    }
}
```

- **Qué problema resuelve:**
  1. Evitar mezclar estelas de la cámara trasera con la frontal al cambiar (se renueva `Procesador`).
  2. Recuperar automáticamente si una cámara queda bloqueada por otra app (espera 8 s = doble de los ~4 s que tarda el cambio en el A56, 1 único intento con la otra cámara, aviso fijo si falla, cancelado en `onPause`).
  3. Evitar un bug real detectado por `InterfazTest`: si `SeekBar`/`RadioGroup` con `android:id` conservan `saveEnabled="true"`, Android restaura su posición *después* de `onCreate()`, disparando sus listeners y sobrescribiendo los parámetros restaurados de `onSaveInstanceState`.
  4. Hacer que el gesto «Atrás» en Android 13–17 (`targetSdk = 37`, donde `onBackPressed()` ya no se invoca por defecto) cierre primero el informe/panel antes de salir de la app, manteniendo `minSdk = 24`.
- **Por qué existe:** `atras` es de tipo `Object` porque `OnBackInvokedCallback` solo existe desde API 33; si fuera un campo tipado de `MainActivity`, versiones antiguas de Android podrían fallar al verificar la clase.
- **Qué ocurriría si se elimina:**
  - Sin renovar `Procesador`, al cambiar de cámara quedarían fantasmas de la cámara anterior o un fallo por cambio de resolución/orientación.
  - Sin `saveEnabled="false"`, al recrear la actividad las barras pisarían los parámetros guardados.
  - Sin `OnBackInvokedDispatcher`, pulsar Atrás en Android 16/17 cerraría la app entera en vez de cerrar el panel avanzado.
- **Alternativa más sencilla:** usar `androidx.activity.ComponentActivity` + `OnBackPressedDispatcher` (añadiría dependencia AndroidX que este proyecto evitó deliberadamente).
- **Ejemplo mínimo independiente (patrón `saveEnabled="false"`):**
```xml
<!-- Evita que Android restaure la barra encima de nuestro Bundle personalizado -->
<SeekBar android:id="@+id/barra" android:saveEnabled="false" ... />
```
- **Respuesta oral de 30 segundos:**
  > «Al cambiar de cámara detenemos `disableView()` para que no quede ningún fotograma en vuelo, creamos un `Procesador` nuevo para vaciar el historial y cambiamos `CAMERA_ID_FRONT/BACK`; en frontal aplicamos un solo `Core.flip`. Cada 0,5 s el latido verifica si pasaron 8 segundos sin recibir fotogramas (con permiso concedido): prueba una sola vez la otra cámara y, si tampoco responde, muestra un aviso fijo sin entrar en bucles. Y usamos `OnBackInvokedDispatcher` en API 33+ junto con `saveEnabled="false"` para que el estado y el botón Atrás funcionen bien en Android 16 y 17.»
- **Posibles repreguntas del docente:**
  - *«¿Por qué `ultimaLlegada` se actualiza antes de `procesador.procesar()`?»* → Para distinguir una cámara averiada (no entrega frames) de un error puntual del procesamiento nativo.
  - *«¿Por qué `Core.flip` se aplica antes del procesador y no después?»* → Para que el texto superpuesto de la vista «Etapas» se dibuje después y no salga invertido como espejo.

---

## Bloque 6 — Desenfoque normalizado, `blendLinear` y `DISTANCIA_EUCLIDEA = 2` (modo legado `siluetas`)

**Archivos congelados:** [`Utilidades.cpp:12,118-122,201-233,252-259`](../../../codigo/Utilidades.cpp#L201-L233)

### Código real explicado línea por línea

```cpp
// Utilidades.cpp:12 y 118-122
const int DISTANCIA_EUCLIDEA = 2; // (1) Valor numérico de cv::DIST_L2 (en OpenCV 5 pasó al módulo geometry)
// ...
bitwise_not(mascara, invertida);                              // (2) 0 en el sujeto, 255 fuera
distanceTransform(invertida, distancia, DISTANCIA_EUCLIDEA, DIST_MASK_3); // (3) Distancia de cada píxel al sujeto
Mat cerca = distancia <= std::max(3, mascara.cols / 10);      // (4) Solo bordes Canny a < 10 % del ancho
```

```cpp
// Utilidades.cpp:201-213 (desenfoque normalizado sin halo negro)
static Mat desenfoqueNormalizado(const Mat &silueta, const Mat &mascara, int radio){
    Size kernel(2 * radio + 1, 2 * radio + 1);
    Mat color, peso, peso3, resultado;
    silueta.convertTo(color, CV_32FC3);            // (5) Color solo dentro del sujeto; 0 (negro) fuera
    mascara.convertTo(peso, CV_32FC1, 1.0 / 255);  // (6) Máscara 1 dentro del sujeto, 0 fuera
    GaussianBlur(color, color, kernel, 0);         // (7) Suma ponderada de colores (contaminada por ceros de fuera)
    GaussianBlur(peso, peso, kernel, 0);           // (8) Fracción de masa real del sujeto que aportó a cada píxel
    peso += 1e-6;                                  // (9) Evita división por cero lejos del sujeto
    cvtColor(peso, peso3, COLOR_GRAY2BGR);         // (10) Repite el peso en 3 canales para dividir BGR
    divide(color, peso3, color);                   // (11) Normaliza: cancela los ceros del fondo -> sin halo oscuro
    color.convertTo(resultado, CV_8UC3);
    return resultado;
}
```

```cpp
// Utilidades.cpp:252-256 (composición con opacidad por píxel)
for(const Estela &estela : historial){
    Mat zona = salida(estela.caja);                // (12) ROI: solo procesa el recuadro de la silueta
    Mat pesos = estela.opacidad * alfaEstela(estela);
    blendLinear(estela.color, zona, pesos, 1.0 - pesos, zona); // (13) Mezcla píxel a píxel sin duplicar el fondo
}
```

- **Qué problema resuelve:**
  1. Si aplicas `GaussianBlur` directo sobre una silueta recortada sobre negro `(0,0,0)`, los bordes del cuerpo se mezclan con negro y producen un halo sucio oscuro; dividir por la máscara desenfocada (convolución normalizada) calcula el promedio **solo sobre píxeles del sujeto**.
  2. `blendLinear` aplica una opacidad distinta en cada píxel (degradado suave en el borde, 0 en el fondo), mientras `addWeighted` usaría un único escalar global para toda la imagen.
  3. `DISTANCIA_EUCLIDEA = 2` garantiza que el mismo código compile tanto en OpenCV 4.14 como en OpenCV 5.0 (donde `DIST_L2` cambió de módulo).
- **Por qué existe:** pertenece al modo experimental `siluetas` del interciclo, conservado sin cambios y respaldado por las pruebas T01–T16 (y `modoSiluetasCalibraYProcesa`).
- **Qué ocurriría si se elimina:**
  - Sin normalizar por `peso`, las estelas en modo `siluetas` tendrían halo negro (fallaría T05/T07).
  - Si se usara `addWeighted` en vez de `blendLinear`, el fondo entero se mezclaría y perdería nitidez (T06 lo prueba explícitamente).
  - Si se escribiera `DIST_L2`, fallaría la compilación con OpenCV 5.0.
- **Alternativa más sencilla:** usar el modo principal `eco` (`EcoBoceto.cpp`), que no necesita segmentación ni fondo ni desenfoque normalizado — justamente por eso el proyecto integrador migró al modo `eco`.
- **Ejemplo mínimo independiente (desenfoque normalizado en 1D):**
  Silueta `[0, 0, 200, 200]` y máscara `[0, 0, 1, 1]` con filtro promedio `[0.25, 0.5, 0.25]` en el borde (índice 2):
  - Sin normalizar: $0{,}25(0) + 0{,}5(200) + 0{,}25(200) = 150$ (**oscurecido de 200 a 150**).
  - Peso desenfocado: $0{,}25(0) + 0{,}5(1) + 0{,}25(1) = 0{,}75$.
  - Normalizado: $150 / 0{,}75 = \mathbf{200}$ (color exacto sin halo negro).
- **Respuesta oral de 30 segundos:**
  > «`Utilidades.cpp` conserva el modo experimental `siluetas` del interciclo. Cuando difuminamos una silueta recortada sobre negro, dividimos el `GaussianBlur` de la imagen entre el `GaussianBlur` de la máscara (más `1e-6` para no dividir entre cero); eso cancela el negro exterior y elimina los halos oscuros. Luego `blendLinear` mezcla solo la caja del sujeto con opacidad por píxel. El valor `DISTANCIA_EUCLIDEA = 2` equivale a `DIST_L2` para compilar sin cambios en OpenCV 4.14 y 5.0.»
- **Posibles repreguntas del docente:**
  - *«¿Por qué abandonaron el modo `siluetas` para el efecto principal?»* → Porque depende de un fondo fijo: falla si la cámara cambia de exposición o si la piel se parece a la pared; el modo `eco` (boceto + eco temporal) funciona desde el primer fotograma sin calibración.
