

#include <iostream> // Librería con funciones de entrada y salida de datos por consola 
#include <cstring> // Manejo de cadenas de texto
#include <cmath> // Operaciones matemáticas
#include <cstdlib> // Librería de funciones estándar de C++

#include <vector> // Listas dinámicas 
#include <random> // Generación y manejo de números pseudo-aleatorios

#include <filesystem>  // Funciones para acceso a directorios
#include <sstream> // Funciones para lectura de datastreams, conversiones de tipo de datos, etc.
#include <fstream> // Funciones para crear archivos de texto y leer archivos 

// Librerías de OpenCV
#include <opencv2/core/core.hpp> // Contiene las funciones básicas para representar imágenes (estructuras de matrices y arreglos, etc.)
#include <opencv2/highgui/highgui.hpp> // Contiene las funciones básicas para crear GUI (interfaz gráfica de usuario)
#include <opencv2/imgproc/imgproc.hpp> // Contiene funciones para procesamiento de imágenes
#include <opencv2/imgcodecs/imgcodecs.hpp> // Contiene los enlaces para carga y manipulación de imágenes en diferentes formatos
#include <opencv2/video/video.hpp> // Librería para visualizción de vídeo y streaming
#include <opencv2/videoio/videoio.hpp> // Librería para lectura/escritura de vídeo y streaming

using namespace std;
using namespace cv;

struct DATA{
    int ancho;
    int alto;
    int canales;
    string ruta;
    //Mat imagen;

    string toString(char sep = ';'){
        stringstream ss;
        ss << ancho << sep << alto << sep << canales << sep << ruta;
        
        return ss.str();
    }
};


vector<DATA> listarDir(string ruta = "./animal dataset/val/cats/"){
    vector<DATA> lista;
    Mat tmp;
    DATA data;

    for (auto const &entry : filesystem::directory_iterator(ruta)){
        if(entry.is_regular_file()){
            //lista.push_back(entry.path());
            //cout << entry.path() << endl;
            tmp = imread(entry.path());

            if(tmp.empty()){ // Este método permite verificar si la imagen está vacía o no
                cout << "Vacío/No pudo leer: " << entry.path() << endl;
            }

            data.ancho = tmp.cols;
            data.alto = tmp.rows;
            data.canales = tmp.channels();
            data.ruta = entry.path();

            lista.push_back(data);
        }
    }

    return lista;
}


int main(int argc, char *argv[]){
    // Realizamos la lectura de la imagen
    Mat imagen = imread("San-Basilio.jpg"); // Si no se especifica la forma de carga, siempre va a cargar la imagen a color
    //Mat imagen = imread("San-Basilio.jpg", IMREAD_GRAYSCALE);

    // Escalamos la imagen
    resize(imagen, imagen, Size(), 0.7, 0.7);

    // Creación de una ventana llamada (Imagen)
    namedWindow("Imagen", WINDOW_AUTOSIZE);

    // Cómo obtener las características de la imagen
    cout << "Ancho: " << imagen.cols << " Alto: " << imagen.rows << " Canales: " << imagen.channels() << endl;

    // Visualizamos la imagen en la ventana llamada "Imagen"
    imshow("Imagen", imagen);

    // Función para pausar la ejecución hasta que se presione alguna tecla
    waitKey(0); // Entre paréntesis va el tiempo de espera, 0 indica que se queda a la espera de que se presione cualquier tecla
    // un valor distinto de cero, representa tiempo de espera en milisegundos

    ofstream _buffer("data.csv", ios::out);
    vector<DATA> listado = listarDir();
    for (int i=0;i<listado.size();i++){
        cout << listado[i].toString() << endl;
        _buffer << listado[i].toString() << endl;
    }
    _buffer.close();

    // Manejo de Punteros
    int x = 23;
    int *pX = &x;
    
    *(pX) = 17;

    cout << "Pos. Memoria: " << pX << " Valor Pos Memoria: " << *(pX) << " x = " << x << endl;

    // Arreglos comunes
    int z[3];
    z[0] = 1;
    z[1] = 2;
    z[2] = 3;

    cout << "z[0] = " << z[0] << endl;

    // Arreglos como punteros de memoria
    int *q = new int[3];
    q[0] = 21;
    q[1] = 22;
    q[2] = 23;

    cout << "q[2] = " << q[2] << " *(q+2) = " << *(q+2) << endl;

    delete [] q;

    // Utilidades *u = new Utilidades();
    // u->serieFibonnaci();
    // delete u;

    stringstream ss;

    ss << "23.37;17;";

    double num = 0;
    int nume = 0;
    ss >> num;

    cout << "num: " << num << endl;

    return 0;
}