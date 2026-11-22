package ups.giiata.estelas;

import android.content.Context;
import android.util.AttributeSet;

import org.opencv.android.JavaCamera2View;

/**
 * Cámara de OpenCV con la API Camera2 que además mide el camino de cada fotograma dentro de la app: conversión
 * YUV -> RGBA, rotación, onCameraFrame (JNI + C++), copia al Bitmap y dibujo en la pantalla.
 */
public class VistaCamara extends JavaCamera2View {
    /** ms del último fotograma, desde que la cámara lo entregó hasta que quedó enviado a la pantalla. */
    public volatile double ultimoMs;

    public VistaCamara(Context contexto, AttributeSet atributos) {
        super(contexto, atributos);
    }

    @Override
    protected void deliverAndDrawFrame(CvCameraViewFrame fotograma) {
        long inicio = System.nanoTime();
        super.deliverAndDrawFrame(fotograma);
        ultimoMs = (System.nanoTime() - inicio) / 1e6;
    }
}
