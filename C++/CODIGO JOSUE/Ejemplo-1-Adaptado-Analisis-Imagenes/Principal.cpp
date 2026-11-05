// Ejemplo 1 adaptado: carga y análisis de imágenes con OpenCV.
//
// Versión propia (con asistencia de IA) del Ejemplo 1 del docente. El original se
// conserva sin cambios en "CODIGO VLADIMIR". Diferencias, en README.md.
//
// Uso:  ./analisis.bin [opciones]      (ver --ayuda)

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace fs = std::filesystem;

namespace {

constexpr char SEPARADOR = ';';  // Mismo separador que el data.csv del docente

// Códigos de salida
constexpr int OK = 0;
constexpr int ERROR_USO = 1;     // argumentos inválidos, ruta inexistente o imagen ilegible
constexpr int ERROR_CSV = 2;     // no se pudo escribir el CSV

struct Opciones {
    // Rutas relativas a esta carpeta: apuntan al dataset del docente sin copiarlo.
    fs::path dir = "../../CODIGO VLADIMIR/Ejemplo-1-Carga-Análisis-Imágenes-OpenCV/animal dataset/val/cats";
    fs::path csv = "salida/imagenes.csv";
    fs::path imagen;              // vacío = no se analiza una imagen suelta
    double escala = 0.7;          // factor del resize de la imagen suelta (como el original)
    bool dirIndicado = false;
    bool mostrar = false;         // abrir ventana con imshow (requiere entorno gráfico)
    bool original = false;        // IMREAD_UNCHANGED: respeta los canales reales del archivo
    bool recursivo = false;
    bool ayuda = false;
};

struct Dato {
    int ancho;
    int alto;
    int canales;
    std::string ruta;
};

struct Resumen {
    int leidas = 0;
    int ilegibles = 0;      // extensión de imagen, pero imread no pudo leerla
    int noImagen = 0;       // archivos con otra extensión: se ignoran
    int errores_fs = 0;     // errores del sistema de archivos al recorrer
};

void mostrarAyuda(const char* programa) {
    std::cout
        << "Uso: " << programa << " [opciones]\n\n"
        << "  --dir RUTA       directorio con imágenes a analizar\n"
        << "                   (por defecto: dataset de gatos del docente)\n"
        << "  --csv ARCHIVO    CSV de salida (por defecto: salida/imagenes.csv)\n"
        << "  --imagen RUTA    analiza además una imagen suelta (ancho, alto, canales, resize)\n"
        << "  --escala F       factor de resize de --imagen (por defecto 0.7)\n"
        << "  --mostrar        muestra --imagen en una ventana (necesita entorno gráfico)\n"
        << "  --original       lee los archivos tal cual (IMREAD_UNCHANGED); sin esto,\n"
        << "                   imread convierte siempre a color de 3 canales, como el original\n"
        << "  --recursivo      entra también en los subdirectorios\n"
        << "  --ayuda          muestra este mensaje\n\n"
        << "Si se da --imagen sin --dir, solo se analiza la imagen.\n"
        << "Códigos de salida: 0 correcto, 1 error de uso o de lectura, 2 error al escribir el CSV.\n";
}

// Devuelve false si el argumento es inválido (el mensaje ya se mostró).
bool leerArgumentos(int argc, char* argv[], Opciones& op) {
    auto valor = [&](int& i, const std::string& nombre, std::string& destino) {
        if (i + 1 >= argc) {
            std::cerr << "Error: " << nombre << " necesita un valor.\n";
            return false;
        }
        destino = argv[++i];
        return true;
    };

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        std::string v;
        if (arg == "--ayuda" || arg == "-h") {
            op.ayuda = true;
        } else if (arg == "--dir") {
            if (!valor(i, arg, v)) return false;
            op.dir = v;
            op.dirIndicado = true;
        } else if (arg == "--csv") {
            if (!valor(i, arg, v)) return false;
            op.csv = v;
        } else if (arg == "--imagen") {
            if (!valor(i, arg, v)) return false;
            op.imagen = v;
        } else if (arg == "--escala") {
            if (!valor(i, arg, v)) return false;
            try {
                std::size_t usados = 0;
                op.escala = std::stod(v, &usados);
                if (usados != v.size() || !(op.escala > 0.0) || op.escala > 10.0) throw std::invalid_argument(v);
            } catch (const std::exception&) {
                std::cerr << "Error: --escala debe ser un número mayor que 0 y hasta 10 (recibido: " << v << ").\n";
                return false;
            }
        } else if (arg == "--mostrar") {
            op.mostrar = true;
        } else if (arg == "--original") {
            op.original = true;
        } else if (arg == "--recursivo") {
            op.recursivo = true;
        } else {
            std::cerr << "Error: opción desconocida '" << arg << "'. Use --ayuda.\n";
            return false;
        }
    }
    return true;
}

bool tieneExtensionDeImagen(const fs::path& ruta) {
    std::string ext = ruta.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    static const std::vector<std::string> permitidas = {
        ".jpg", ".jpeg", ".png", ".bmp", ".tif", ".tiff", ".webp", ".pbm", ".pgm", ".ppm"};
    return std::find(permitidas.begin(), permitidas.end(), ext) != permitidas.end();
}

// Entrecomilla el campo solo si contiene el separador, comillas o saltos de línea.
std::string campoCsv(const std::string& texto) {
    if (texto.find_first_of(std::string(1, SEPARADOR) + "\"\n\r") == std::string::npos) return texto;
    std::string salida = "\"";
    for (char c : texto) {
        if (c == '"') salida += '"';
        salida += c;
    }
    return salida + '"';
}

// Recorre un iterador de directorio sin lanzar excepciones: los errores se cuentan.
template <class Iterador>
void juntarArchivos(Iterador it, std::vector<fs::path>& salida, Resumen& resumen) {
    const Iterador fin;
    std::error_code ec;
    while (it != fin) {
        const bool regular = it->is_regular_file(ec);
        if (ec) {
            std::cerr << "Aviso: no se pudo examinar " << it->path().string() << ": " << ec.message() << "\n";
            ++resumen.errores_fs;
        } else if (regular) {
            salida.push_back(it->path());
        }
        it.increment(ec);
        if (ec) {
            std::cerr << "Aviso: se interrumpió el recorrido: " << ec.message() << "\n";
            ++resumen.errores_fs;
            break;
        }
    }
}

// Lee una imagen. Devuelve un Mat vacío (y avisa) si no se pudo.
cv::Mat leerImagen(const fs::path& ruta, bool original) {
    try {
        return cv::imread(ruta.string(), original ? cv::IMREAD_UNCHANGED : cv::IMREAD_COLOR);
    } catch (const cv::Exception& e) {
        std::cerr << "Aviso: OpenCV falló al leer " << ruta.string() << ": " << e.what() << "\n";
        return cv::Mat();
    }
}

int analizarImagenSuelta(const Opciones& op) {
    std::error_code ec;
    if (!fs::is_regular_file(op.imagen, ec)) {
        std::cerr << "Error: la imagen '" << op.imagen.string() << "' no existe o no es un archivo.\n";
        return ERROR_USO;
    }
    cv::Mat imagen = leerImagen(op.imagen, op.original);
    if (imagen.empty()) {
        std::cerr << "Error: no se pudo leer '" << op.imagen.string() << "' como imagen.\n";
        return ERROR_USO;
    }
    std::cout << "Imagen: " << op.imagen.string() << "\n"
              << "Ancho: " << imagen.cols << " Alto: " << imagen.rows
              << " Canales: " << imagen.channels() << "\n";

    cv::Mat reducida;
    cv::resize(imagen, reducida, cv::Size(), op.escala, op.escala);  // imagen ya validada
    std::cout << "Tras resize x" << op.escala << " -> Ancho: " << reducida.cols
              << " Alto: " << reducida.rows << "\n";

    if (op.mostrar) {
        try {
            cv::namedWindow("Imagen", cv::WINDOW_AUTOSIZE);
            cv::imshow("Imagen", reducida);
            cv::waitKey(0);  // 0 = espera una tecla
        } catch (const cv::Exception& e) {
            std::cerr << "Aviso: no se pudo abrir la ventana (¿hay entorno gráfico?): " << e.what() << "\n";
        }
    }
    return OK;
}

int analizarDirectorio(const Opciones& op) {
    std::error_code ec;
    if (!fs::exists(op.dir, ec) || ec) {
        std::cerr << "Error: el directorio '" << op.dir.string() << "' no existe"
                  << (ec ? " (" + ec.message() + ")" : "") << ".\n"
                  << "Sugerencia: ejecute desde la carpeta del ejemplo o indique --dir RUTA.\n";
        return ERROR_USO;
    }
    if (!fs::is_directory(op.dir, ec)) {
        std::cerr << "Error: '" << op.dir.string() << "' no es un directorio.\n";
        return ERROR_USO;
    }

    // El directorio raíz se abre sin skip_permission_denied: si no se puede leer, es un error
    // explícito y no un "0 imágenes" silencioso. Los subdirectorios sí se saltan si no hay permiso.
    {
        fs::directory_iterator prueba(op.dir, ec);
        if (ec) {
            std::cerr << "Error: no se puede leer '" << op.dir.string() << "': " << ec.message() << ".\n";
            return ERROR_USO;
        }
    }

    Resumen resumen;
    std::vector<fs::path> archivos;
    const auto opciones = fs::directory_options::skip_permission_denied;
    if (op.recursivo) {
        fs::recursive_directory_iterator it(op.dir, opciones, ec);
        if (ec) {
            std::cerr << "Error: no se pudo abrir '" << op.dir.string() << "': " << ec.message() << ".\n";
            return ERROR_USO;
        }
        juntarArchivos(it, archivos, resumen);
    } else {
        fs::directory_iterator it(op.dir, opciones, ec);
        if (ec) {
            std::cerr << "Error: no se pudo abrir '" << op.dir.string() << "': " << ec.message() << ".\n";
            return ERROR_USO;
        }
        juntarArchivos(it, archivos, resumen);
    }

    // directory_iterator no garantiza orden: se ordena para que el CSV sea reproducible.
    std::sort(archivos.begin(), archivos.end());

    std::vector<Dato> datos;
    for (const fs::path& ruta : archivos) {
        if (!tieneExtensionDeImagen(ruta)) {
            ++resumen.noImagen;
            continue;
        }
        cv::Mat imagen = leerImagen(ruta, op.original);  // se libera al terminar cada iteración
        if (imagen.empty()) {
            std::cerr << "Aviso: se omite (corrupta o ilegible): " << ruta.string() << "\n";
            ++resumen.ilegibles;
            continue;
        }
        datos.push_back({imagen.cols, imagen.rows, imagen.channels(), ruta.string()});
        ++resumen.leidas;
    }

    // Escritura del CSV
    const fs::path padre = op.csv.parent_path();
    if (!padre.empty()) {
        fs::create_directories(padre, ec);
        if (ec) {
            std::cerr << "Error: no se pudo crear '" << padre.string() << "': " << ec.message() << ".\n";
            return ERROR_CSV;
        }
    }
    std::ofstream archivoCsv(op.csv);
    if (!archivoCsv) {
        std::cerr << "Error: no se pudo abrir '" << op.csv.string() << "' para escribir.\n";
        return ERROR_CSV;
    }
    archivoCsv << "ancho" << SEPARADOR << "alto" << SEPARADOR << "canales" << SEPARADOR << "ruta\n";
    for (const Dato& d : datos) {
        archivoCsv << d.ancho << SEPARADOR << d.alto << SEPARADOR << d.canales << SEPARADOR
                   << campoCsv(d.ruta) << "\n";
    }
    archivoCsv.close();
    if (archivoCsv.fail()) {
        std::cerr << "Error: falló la escritura de '" << op.csv.string() << "'.\n";
        return ERROR_CSV;
    }

    std::cout << "Directorio: " << op.dir.string() << (op.recursivo ? " (recursivo)" : "") << "\n"
              << "Imágenes leídas: " << resumen.leidas << "\n"
              << "Omitidas por ilegibles: " << resumen.ilegibles << "\n"
              << "Archivos ignorados (no son imagen): " << resumen.noImagen << "\n";
    if (resumen.errores_fs > 0) {
        std::cout << "Errores del sistema de archivos: " << resumen.errores_fs << "\n";
    }
    std::cout << "CSV escrito en: " << op.csv.string() << "\n";
    return OK;
}

}  // namespace

int main(int argc, char* argv[]) {
    Opciones op;
    if (!leerArgumentos(argc, argv, op)) return ERROR_USO;
    if (op.ayuda) {
        mostrarAyuda(argv[0]);
        return OK;
    }

    const bool soloImagen = !op.imagen.empty() && !op.dirIndicado;

    if (!op.imagen.empty()) {
        const int codigo = analizarImagenSuelta(op);
        if (codigo != OK) return codigo;
    }
    if (soloImagen) return OK;

    return analizarDirectorio(op);
}
