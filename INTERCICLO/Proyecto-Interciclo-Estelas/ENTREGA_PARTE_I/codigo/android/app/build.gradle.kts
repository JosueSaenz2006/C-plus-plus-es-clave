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
        versionCode = 4
        versionName = "1.3-eco-boceto"
        manifestPlaceholders["appLabel"] = "Eco Boceto"
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        externalNativeBuild {
            cmake {
                // libopencv_java4.so usa c++_shared: la librería propia debe usar la misma STL.
                arguments += listOf("-DOpenCV_DIR=$opencvSdk/native/jni", "-DANDROID_STL=c++_shared")
            }
        }
    }

    buildTypes {
        debug {
            applicationIdSuffix = ".opencl"
            versionNameSuffix = "-experimental-opencl"
            manifestPlaceholders["appLabel"] = "Eco Boceto OpenCL experimental"
        }
    }

    splits {
        abi {
            isEnable = true
            reset()
            include("arm64-v8a")
        }
    }
    // El SDK de OpenCV trae también armeabi-v7a y x86, para los que no se compila la librería propia: no se empaquetan
    // (sin esto el APK universal las incluiría y en esos equipos la app no podría cargar libestelas.so).
    packaging {
        jniLibs {
            excludes += listOf("lib/armeabi-v7a/**", "lib/x86/**")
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
