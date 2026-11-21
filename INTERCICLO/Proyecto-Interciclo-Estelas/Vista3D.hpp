// Vista3D.hpp
// Etapa 3 del integrador: la salida del efecto como textura dinámica de un objeto 3D en una ventana VTK (cv::viz).
// Se usa la convención de OpenCV en todo: x a la derecha, y hacia abajo, z hacia adelante (modelo pinhole, Unidad 1).
//   píxel (u, v) -> textura (s, t) = ((u + 1/2) / W, (v + 1/2) / H) -> punto local ((s - 1/2) * ancho, (t - 1/2) * alto, 0)
//   local -> objeto (pose de la cara) -> mundo (giro del objeto) -> cámara (inversa de su pose) -> pantalla (K)
// Plano: viz::WImage3D. Prisma: viz::WMesh con coordenadas de textura y una sola textura para las seis caras.
// La geometría (caras, malla, poses, proyección) no usa viz: se puede probar sin ventana.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include <opencv2/core/core.hpp>
#include <opencv2/core/affine.hpp>

using namespace std;
using namespace cv;

const double ALTO_OBJETO = 3.0; // alto del plano y del prisma, en unidades del mundo

struct Cara{
    Affine3d pose; // local -> objeto: columnas de R = ejes locales x, y, z (z hacia adentro); t = centro de la cara
    Size2d tam;    // ancho y alto de la cara
};

Size2d tamPlano(Size imagen);                                // alto = ALTO_OBJETO, ancho con la proporción de la imagen
vector<Cara> carasPrisma(Size imagen);                       // prisma ancho x alto x alto: frente, atrás, der., izq., arriba, abajo
Vec2d coordTextura(Point2d pixel, Size imagen);              // píxel (u, v) -> (s, t) en [0, 1]
Vec3d puntoLocal(Vec2d st, Size2d tamCara);                  // (s, t) -> punto de la cara en su sistema local (z = 0)
// Malla del prisma: 24 vértices (4 por cara), sus (s, t) y 12 triángulos en el formato de viz::Mesh (3, a, b, c, ...).
void mallaPrisma(Size imagen, Mat &vertices, Mat &coordTex, Mat &triangulos);
Affine3d poseObjeto(double anguloGrados);                    // giro alrededor del eje vertical (y)
Affine3d poseCamara(Vec3d posicion, Vec3d foco, Vec3d ejeY); // cámara -> mundo, como viz::makeCameraPose
Affine3d camaraInicial(int objeto);                          // vista con la que empieza cada objeto
Point2d proyectar(const Matx33d &K, const Affine3d &camara, Vec3d puntoMundo); // pinhole: K * (R^T (P - C)), / Z

class Vista3D{
    public:
        enum{ PLANO = 0, PRISMA = 1 };

        // fueraDePantalla: VTK dibuja con EGL en la GPU, sin abrir ventanas (pruebas y exportación de vídeo).
        Vista3D(const string &nombre, Size ventana, bool fueraDePantalla);
        ~Vista3D();
        static bool disponible();   // OpenCV compilado con el módulo viz
        static string versionVTK();

        void mostrar(const Mat &bgr, int objeto, double anguloGrados); // textura nueva (una copia) en el plano o el prisma
        void texto(const string &lineas);               // métricas sobre la vista (esquina inferior izquierda)
        void presentar();                               // dibuja y atiende ratón y teclado (al menos 1 ms)
        Mat captura();                                  // dibuja y lee la imagen de la ventana (BGR)
        bool cerrada();                                 // el usuario cerró la ventana (q o el botón de cerrar)
        int tecla();                                    // última tecla pulsada en la vista 3D (-1 si ninguna)
        Matx33d intrinsecos();                          // K de la cámara VTK actual (píxeles)
        Affine3d camara();                              // pose de la cámara (cámara -> mundo)
        void fijarCamara(const Affine3d &pose);

    private:
        struct Impl;
        unique_ptr<Impl> impl; // viz queda dentro de Vista3D.cpp
};
