plugins {
    id("com.android.application")
}

// Misma carpeta del OpenCV Android SDK que settings.gradle.kts usa para el módulo :opencv.
val opencvSdk = project(":opencv").projectDir

android {
    namespace = "ups.giiata.estelas"
    compileSdk = 37
    ndkVersion = "30.0.16248370"

    defaultConfig {
        applicationId = "ups.giiata.estelas"
        minSdk = 24
        targetSdk = 37
        versionCode = 1
        versionName = "1.0-etapa4"
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        ndk {
            abiFilters += listOf("arm64-v8a", "x86_64") // teléfonos actuales y el emulador
        }
        externalNativeBuild {
            cmake {
                // libopencv_java4.so usa c++_shared: la librería propia debe usar la misma STL.
                arguments += listOf("-DOpenCV_DIR=$opencvSdk/native/jni", "-DANDROID_STL=c++_shared")
            }
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17 // la misma versión que el módulo de OpenCV
        targetCompatibility = JavaVersion.VERSION_17
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
}

dependencies {
    implementation(project(":opencv"))
    androidTestImplementation("androidx.test:core:1.7.0")
    androidTestImplementation("androidx.test:runner:1.7.0")
    androidTestImplementation("androidx.test:rules:1.7.0")
    androidTestImplementation("androidx.test.ext:junit:1.3.0")
}
