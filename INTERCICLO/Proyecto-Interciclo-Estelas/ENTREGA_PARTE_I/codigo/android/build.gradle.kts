// Proyecto Android de la Etapa 4: AGP 9.5 (necesita Gradle >= 9.6 y JDK >= 17).
plugins {
    id("com.android.application") version "9.5.2" apply false
    id("com.android.library") version "9.5.2" apply false
}

// Módulo :opencv (el build.gradle del OpenCV Android SDK, sin modificar ese archivo): se alinea con la app, que es lo
// que la sección 3.5 del tutorial hace a mano en Project Structure. El SDK trae compileSdk 34 y usaría el NDK por
// defecto de AGP; ninguno de los dos está instalado.
project(":opencv") {
    pluginManager.withPlugin("com.android.library") {
        extensions.configure<com.android.build.api.variant.LibraryAndroidComponentsExtension> {
            finalizeDsl { android ->
                android.compileSdk = 37
                android.ndkVersion = "30.0.16248370"
            }
        }
    }
}
