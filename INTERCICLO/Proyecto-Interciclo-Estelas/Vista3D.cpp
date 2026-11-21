// Vista3D.cpp
// Geometría del objeto 3D y ventana cv::viz con la salida del efecto como textura dinámica.

#include "Vista3D.hpp"

#include <cmath>   // cos, sin
#include <cstdlib> // setenv

#ifdef CON_VISTA_3D
#include <opencv2/viz.hpp>
#endif

// ---------- Geometría (sin viz) ----------

Size2d tamPlano(Size imagen){
    return Size2d(ALTO_OBJETO * imagen.width / imagen.height, ALTO_OBJETO);
}

// Pose local -> objeto a partir de los ejes locales (columnas de R) y del centro, como viz::makeTransformToGlobal.
static Affine3d ejes(Vec3d x, Vec3d y, Vec3d z, Vec3d centro){
    return Affine3d(Matx33d(x[0], y[0], z[0],
                            x[1], y[1], z[1],
                            x[2], y[2], z[2]), centro);
}

vector<Cara> carasPrisma(Size imagen){
    double w = ALTO_OBJETO * imagen.width / imagen.height, h = ALTO_OBJETO, p = ALTO_OBJETO; // profundidad = alto
    // x local = columnas de la imagen, y local = filas, z local = hacia adentro del prisma. viz dibuja la imagen derecha
    // vista desde -z local, así que cada cara se ve derecha desde afuera. Las seis bases son ortonormales y directas
    // (x × y = z). Con profundidad = alto, cuatro caras conservan la proporción de la imagen; las laterales son cuadradas.
    return {
        {ejes({1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0, 0, -p / 2}), {w, h}},  // frente: mira a -z, hacia la cámara inicial
        {ejes({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, p / 2}), {w, h}}, // atrás
        {ejes({0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, {w / 2, 0, 0}), {p, h}},  // derecha
        {ejes({0, 0, -1}, {0, 1, 0}, {1, 0, 0}, {-w / 2, 0, 0}), {p, h}}, // izquierda
        {ejes({1, 0, 0}, {0, 0, -1}, {0, 1, 0}, {0, -h / 2, 0}), {w, p}}, // arriba (en OpenCV, y apunta hacia abajo)
        {ejes({1, 0, 0}, {0, 0, 1}, {0, -1, 0}, {0, h / 2, 0}), {w, p}},  // abajo
    };
}

Vec2d coordTextura(Point2d pixel, Size imagen){
    return Vec2d((pixel.x + 0.5) / imagen.width, (pixel.y + 0.5) / imagen.height); // centro del píxel
}

Vec3d puntoLocal(Vec2d st, Size2d tamCara){
    return Vec3d((st[0] - 0.5) * tamCara.width, (st[1] - 0.5) * tamCara.height, 0);
}

void mallaPrisma(Size imagen, Mat &vertices, Mat &coordTex, Mat &triangulos){
    vector<Cara> caras = carasPrisma(imagen);
    vertices.create(1, 24, CV_64FC3);
    coordTex.create(1, 24, CV_64FC2);
    triangulos.create(1, 6 * 2 * 4, CV_32SC1);
    const Vec2d esquinas[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; // (s, t): arriba-izq., arriba-der., abajo-der., abajo-izq.
    int *t = triangulos.ptr<int>();
    for(int i = 0; i < 6; i++){
        for(int k = 0; k < 4; k++){
            vertices.at<Vec3d>(0, 4 * i + k) = caras[i].pose * puntoLocal(esquinas[k], caras[i].tam); // local -> objeto
            coordTex.at<Vec2d>(0, 4 * i + k) = esquinas[k];
        }
        // Dos triángulos por cara. viz dibuja cada polígono como una tira de triángulos: con 3 vértices es un triángulo.
        int b = 4 * i, cara[8] = {3, b, b + 1, b + 2, 3, b, b + 2, b + 3};
        for(int v : cara){
            *t++ = v;
        }
    }
}

Affine3d poseObjeto(double anguloGrados){
    double a = anguloGrados * CV_PI / 180, c = cos(a), s = sin(a);
    return Affine3d(Matx33d(c, 0, s,
                            0, 1, 0,
                            -s, 0, c), Vec3d(0, 0, 0)); // R_y(a): gira alrededor del eje vertical
}

Affine3d poseCamara(Vec3d posicion, Vec3d foco, Vec3d ejeY){
    Vec3d z = normalize(foco - posicion); // la cámara mira hacia el foco
    Vec3d x = normalize(ejeY.cross(z));
    Vec3d y = z.cross(x);                 // abajo en la imagen
    return ejes(x, y, z, posicion);
}

Affine3d camaraInicial(int objeto){
    // Eje y de la cámara hacia +y del mundo (abajo): la textura se ve derecha, como una imagen de OpenCV.
    return objeto == Vista3D::PRISMA ? poseCamara({6, -4.5, -9.5}, {0, 0, 0}, {0, 1, 0})
                                     : poseCamara({0, 0, -6.6}, {0, 0, 0}, {0, 1, 0});
}

Point2d proyectar(const Matx33d &K, const Affine3d &camara, Vec3d puntoMundo){
    Vec3d c = camara.inv() * puntoMundo; // mundo -> cámara: R^T (P - C)
    return Point2d(K(0, 0) * c[0] / c[2] + K(0, 2), K(1, 1) * c[1] / c[2] + K(1, 2));
}

// ---------- Ventana cv::viz ----------

#ifdef CON_VISTA_3D
struct Vista3D::Impl{
    viz::Viz3d ventana;
    viz::WText letrero;
    viz::WImage3D plano;  // objeto PLANO
    viz::Mesh malla;      // objeto PRISMA: geometría fija; la textura cambia en cada fotograma
    Size tamImagen;       // si cambia, se rehace la escena (el ancho del objeto depende de la proporción)
    int objeto = -1;      // objeto construido (-1: todavía ninguno)
    int objetoCamara = -1;
    int ultimaTecla = -1;
    bool fueraDePantalla = false;

    explicit Impl(const string &nombre)
        : ventana(nombre), letrero(" ", Point(10, 10), 14, viz::Color::white()),
          plano(Mat(1, 1, CV_8UC3, Scalar::all(0)), Size2d(1, 1)){}
};
#else
struct Vista3D::Impl{};
#endif

Vista3D::Vista3D(const string &nombre, Size ventana, bool fueraDePantalla){
#ifdef CON_VISTA_3D
    if(fueraDePantalla){
        setenv("VTK_DEFAULT_OPENGL_WINDOW", "vtkEGLRenderWindow", 0); // EGL: dibuja en la GPU sin servidor gráfico
    }
    impl = make_unique<Impl>(nombre);
    impl->fueraDePantalla = fueraDePantalla;
    viz::Viz3d &v = impl->ventana;
    if(fueraDePantalla){
        v.setOffScreenRendering();
    }
    v.setWindowSize(ventana);
    v.setBackgroundColor(viz::Color(25, 25, 25));
    v.showWidget("letrero", impl->letrero);
    v.registerKeyboardCallback([](const viz::KeyboardEvent &e, void *dato){
        if(e.action == viz::KeyboardEvent::KEY_DOWN){
            static_cast<Impl *>(dato)->ultimaTecla = e.code; // se atiende en el bucle principal, no dentro de VTK
        }
    }, impl.get());
#else
    (void)nombre;
    (void)ventana;
    (void)fueraDePantalla;
#endif
}

Vista3D::~Vista3D() = default;

bool Vista3D::disponible(){
#ifdef CON_VISTA_3D
    return true;
#else
    return false;
#endif
}

string Vista3D::versionVTK(){
    string info = getBuildInformation(); // "VTK support: YES (ver 9.7.1)": la versión con la que se compiló viz
    size_t pos = info.find("VTK support:");
    size_t ver = pos == string::npos ? string::npos : info.find("ver ", pos);
    return ver == string::npos ? "no disponible" : info.substr(ver + 4, info.find(')', ver) - ver - 4);
}

void Vista3D::mostrar(const Mat &bgr, int objeto, double anguloGrados){
#ifdef CON_VISTA_3D
    CV_Assert(bgr.type() == CV_8UC3 && !bgr.empty());
    Impl &d = *impl;
    Affine3d giro = poseObjeto(anguloGrados); // objeto -> mundo
    bool rehacer = objeto != d.objeto || bgr.size() != d.tamImagen; // otro objeto u otra proporción
    if(rehacer){
        d.ventana.removeAllWidgets();
        d.ventana.showWidget("letrero", d.letrero);
        d.tamImagen = bgr.size();
        if(objeto == PRISMA){
            mallaPrisma(d.tamImagen, d.malla.cloud, d.malla.tcoords, d.malla.polygons);
        }else{
            d.plano = viz::WImage3D(bgr, tamPlano(d.tamImagen)); // WImage3D ya dibuja sin iluminación: colores exactos
            d.ventana.showWidget("plano", d.plano, giro);
        }
    }
    if(objeto == PRISMA){
        // viz no permite cambiar la textura de una malla: se crea una nueva con la misma geometría y la imagen nueva
        // (una copia de la imagen, una sola textura para las seis caras) y reemplaza a la anterior.
        d.malla.texture = bgr;
        viz::WMesh prisma(d.malla);
        prisma.setRenderingProperty(viz::LIGHTING, 0); // sin iluminación: la textura se ve con sus colores exactos
        d.ventana.showWidget("prisma", prisma, giro);
    }else if(!rehacer){
        d.plano.setImage(bgr); // una copia BGR -> RGB a una textura nueva
        d.ventana.setWidgetPose("plano", giro);
    }
    if(rehacer){
        // Volumen que barre el objeto al girar alrededor de y (radio = distancia del eje a la arista más lejana), invisible
        // (opacidad 0). VTK calcula los planos de recorte de la cámara con los límites de lo que hay en la escena: sin
        // este volumen, el plano (de grosor cero) queda con un rango de recorte de ±1 % y se corta al girar.
        Size2d t = tamPlano(d.tamImagen);
        double r = objeto == PRISMA ? norm(Vec2d(t.width / 2, ALTO_OBJETO / 2)) : t.width / 2;
        viz::WCube volumen(Point3d(-r, -t.height / 2, -r), Point3d(r, t.height / 2, r), false);
        volumen.setRenderingProperty(viz::OPACITY, 0.0);
        d.ventana.showWidget("volumen de giro", volumen);
        // La cámara se coloca con el objeto ya en la escena: setViewerPose fija la dirección de la vista y resetCamera
        // pone el foco en el centro del objeto (el ratón gira alrededor de él) y recalcula los planos de recorte.
        if(objeto != d.objetoCamara){
            d.ventana.setViewerPose(camaraInicial(objeto));
            d.ventana.resetCamera();
            d.objetoCamara = objeto;
        }
        // Ejes del mundo a la izquierda del objeto: x rojo (derecha), y verde (abajo), z azul (adelante).
        d.ventana.showWidget("ejes", viz::WCoordinateSystem(0.8), Affine3d(Matx33d::eye(), Vec3d(-t.width / 2 - 1.5, t.height / 2, 0)));
        d.objeto = objeto;
    }
#else
    (void)bgr;
    (void)objeto;
    (void)anguloGrados;
#endif
}

void Vista3D::texto(const string &lineas){
#ifdef CON_VISTA_3D
    impl->letrero.setText(lineas.empty() ? " " : lineas);
#else
    (void)lineas;
#endif
}

void Vista3D::presentar(){
#ifdef CON_VISTA_3D
    if(!impl->fueraDePantalla){
        impl->ventana.spinOnce(1, true); // dibuja y atiende los eventos de la ventana durante 1 ms
    }
#endif
}

Mat Vista3D::captura(){
#ifdef CON_VISTA_3D
    return impl->ventana.getScreenshot();
#else
    return Mat();
#endif
}

bool Vista3D::cerrada(){
#ifdef CON_VISTA_3D
    return !impl->fueraDePantalla && impl->ventana.wasStopped();
#else
    return false;
#endif
}

int Vista3D::tecla(){
#ifdef CON_VISTA_3D
    int t = impl->ultimaTecla;
    impl->ultimaTecla = -1;
    return t;
#else
    return -1;
#endif
}

Matx33d Vista3D::intrinsecos(){
#ifdef CON_VISTA_3D
    viz::Camera c = impl->ventana.getCamera();
    return Matx33d(c.getFocalLength()[0], 0, c.getPrincipalPoint()[0],
                   0, c.getFocalLength()[1], c.getPrincipalPoint()[1],
                   0, 0, 1);
#else
    return Matx33d::eye();
#endif
}

Affine3d Vista3D::camara(){
#ifdef CON_VISTA_3D
    return impl->ventana.getViewerPose();
#else
    return Affine3d::Identity();
#endif
}

void Vista3D::fijarCamara(const Affine3d &pose){
#ifdef CON_VISTA_3D
    impl->ventana.setViewerPose(pose);
#else
    (void)pose;
#endif
}
