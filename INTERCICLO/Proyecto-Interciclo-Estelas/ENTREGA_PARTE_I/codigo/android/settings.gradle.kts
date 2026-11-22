pluginManagement {
    repositories {
        google()
        mavenCentral()
        gradlePluginPortal()
    }
}
dependencyResolutionManagement {
    repositories {
        google()
        mavenCentral()
    }
}

rootProject.name = "Estelas"

// Ruta del OpenCV Android SDK 4.14: opencv.dir en local.properties (no se versiona; cada equipo pone la suya).
// Es el paso 3.4 del tutorial, sin escribir una ruta absoluta en el proyecto.
val propiedadesLocales = java.util.Properties().apply {
    val archivo = file("local.properties")
    if (archivo.exists()) archivo.inputStream().use { load(it) }
}
val opencvSdk = propiedadesLocales.getProperty("opencv.dir")
    ?: error("Falta opencv.dir en local.properties: carpeta sdk del OpenCV Android SDK 4.14")

include(":app")
include(":opencv")
project(":opencv").projectDir = java.io.File(opencvSdk)
