# Eco Boceto 1.2 en un teléfono físico: Samsung Galaxy A56

Sesión del 24 de noviembre de 2026, por depuración USB con `adb`.

**Alcance:** se instaló solo Eco Boceto, solo en el usuario principal. No se concedieron permisos automáticos: el permiso de cámara lo dio la persona usuaria. No se accedió a otras apps ni a archivos personales.

## Dispositivo

| Dato | Valor |
|---|---|
| Modelo | Samsung SM-A566E (Galaxy A56) |
| Sistema | Android 17 (SDK 37), arm64-v8a |
| SoC y GPU | Samsung s5e8855 (Exynos 1580); GPU Xclipse 540 (OpenGL ES 3.2 sobre Vulkan) |
| OpenCL | El fabricante publica `libOpenCL.so` para apps y el cargador la habilitó para la app (`uses_libraries=libOpenCL.so`). Aun así, OpenCV 4.14 informa `haveOpenCL()=0`: **no encontró un runtime OpenCL utilizable**. La app usa la CPU y lo indica |

## APK verificado antes de instalar

**Archivo:** `app-arm64-v8a-debug.apk`, versión `1.2-eco-boceto`. SHA-256 `29f5301e…bb598118`, igual al registrado y al de la compilación local.

**Comprobaciones:**
- único permiso: `CAMERA`;
- código nativo: solo arm64-v8a;
- firmado con la clave de depuración de este equipo.

## Resultados

**Funciona:**
- instalación y apertura;
- permiso de cámara;
- cámara en tiempo real y EN DIRECTO;
- Original / Eco Boceto;
- estelas de 0 a 8 y ↺ al preset (4);
- panel avanzado, ayuda y Atrás.

**Registro por segundo de la app** (`registro_20261124_185633.csv`, 779 filas, 13,4 min, 480×640, CPU):

| Métrica | Mediana |
|---|---|
| FPS en pantalla | 29,7 |
| Nativo | 21,0 ms |
| Extremo a extremo | 32,7 ms |
| RAM | 271 MB (máximo 299) |
| CPU del proceso | 264 % de un núcleo, de 8 |
| Estado térmico | Máximo «leve» |
| Batería | 31,4 → 33,7 °C |

**Benchmark de la app, solo CPU** (`benchmark_20261124_190021/`):

| Configuración | Mediana | p95 | FPS |
|---|---|---|---|
| 640×480 | 18,45 ms | 18,99 ms | 54 |
| 1280×720 | 51,73 ms | 54,03 ms | 19,6 |
| 640×480 a 30 FPS | 21,45 ms | 24,29 ms | — |

**Capturas** (`01`–`06`, sin la barra de estado): la interfaz, la vista Original, el panel con las métricas, la ayuda y el resultado del benchmark.
- `02_vista_original.png` es una foto real, sin efecto, de la mesa y el fondo de la casa, con una billetera y documentos. Por privacidad queda solo en el equipo local: Git la ignora y ningún documento la enlaza.
- Ninguna captura muestra el rostro de una persona.

## Hallazgos y límites

- **Ícono de ajustes cortado:** en esta pantalla queda parcialmente fuera, en el borde derecho de la barra superior, aunque sigue respondiendo al toque. No se corrigió en esta sesión, que era una prueba sin cambios de código. Se corrigió en la 1.3 (`docs/APP_ECO_BOCETO.md`, sección 15).
- **Prueba con movimiento:** la sesión con la persona moviéndose frente a la cámara no se completó en la 1.2.
- **CPU frente a OpenCL:** no se comparó, porque OpenCL no está disponible.
