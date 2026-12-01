// Autoprueba con imágenes SINTÉTICAS (no son material del docente).
// Intercala píxeles grises y de color al azar con cada patrón, con el grupo gris en 0 y en 1,
// con dimensiones pares e impares, y comprueba que detectarPatron + separar los recuperan exactamente.
// Uso (desde build/): ./prueba.bin   -> termina con código 0 si todo pasa

#define main principalOriginal // reutiliza las funciones de Principal.cpp sin duplicarlas
#include "Principal.cpp"
#undef main

int main(){
    RNG rng(2026);
    int fallos = 0;
    int tam[2][2] = {{160, 720}, {161, 721}}; // {filas, columnas}: pares e impares

    for(int t=0;t<2;t++){
        for(int patron=0;patron<3;patron++){
            for(int gris=0;gris<2;gris++){
                Mat imagen(tam[t][0], tam[t][1], CV_8UC3);

                for(int i=0;i<imagen.rows;i++){
                    for(int j=0;j<imagen.cols;j++){
                        int v = rng.uniform(0, 256);
                        if(grupo(i, j, patron)==gris)
                            imagen.at<Vec3b>(i,j) = Vec3b(v, v, v);
                        else // G = v + (1..254) mód 256: nunca igual a B, así el píxel nunca es gris
                            imagen.at<Vec3b>(i,j) = Vec3b(v, (v+1+rng.uniform(0, 254))%256, rng.uniform(0, 256));
                    }
                }

                int grupoGris = -1;
                int detectado = detectarPatron(imagen, grupoGris);
                Mat palabra, numero;
                separar(imagen, detectado, grupoGris, palabra, numero);

                // Cada píxel debe estar en su posición compactada; si dos chocaran, uno se perdería
                int errores = 0;
                for(int i=0;i<imagen.rows;i++){
                    for(int j=0;j<imagen.cols;j++){
                        int fila = (patron==1) ? i/2 : i;
                        int columna = (patron==1) ? j : j/2;

                        if(grupo(i, j, patron)==gris){
                            if(palabra.at<uchar>(fila, columna)!=imagen.at<Vec3b>(i,j)[0])
                                errores++;
                        }else if(numero.at<Vec3b>(fila, columna)!=imagen.at<Vec3b>(i,j)){
                            errores++;
                        }
                    }
                }

                bool ok = detectado==patron && grupoGris==gris && errores==0;
                cout << (ok ? "OK    " : "FALLO ") << imagen.cols << "x" << imagen.rows << " " << nombrePatron[patron]
                     << " grupo gris=" << gris << " errores=" << errores << endl;
                if(!ok)
                    fallos++;
            }
        }
    }

    cout << (fallos==0 ? "Todas las pruebas pasaron" : "HAY FALLOS") << endl;
    return fallos;
}
