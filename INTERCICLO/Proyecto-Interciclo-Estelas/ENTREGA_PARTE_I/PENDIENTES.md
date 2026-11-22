# Pendientes que dependen del profesor, del hardware o del estudiante

> **Estado vigente (Etapa 6):** [REVISION_FINAL_PARTE_I.md](REVISION_FINAL_PARTE_I.md), secciones 1 y 4.
> Índice: [README.md](README.md) · Matriz: [MATRIZ_CUMPLIMIENTO_PARTE_I.md](MATRIZ_CUMPLIMIENTO_PARTE_I.md)

Estado al 21 de noviembre de 2026. Ninguno de estos puntos se puede resolver desde el código. Nada de lo que sigue se supone ni se deduce.

## A. Confirmar con el profesor

| # | Pregunta | Por qué importa |
|---|---|---|
| A1 | ¿Qué día y a qué hora es la demostración en vivo de la Parte I («semana de revisión de exámenes interciclo»)? | Si es antes del 30 de noviembre, hay que adelantar el teléfono, la cámara y el ensayo |
| A2 | ¿Qué se sube a AVAC el 30 de noviembre: código, enlace al informe, enlace al video? | La actividad cierra el lunes 30 a las 23:59 (dato de AVAC al 20 de noviembre, no verificado en esta sesión) |
| A3 | ¿Qué herramienta Web 2.0 acepta: Google Sites, Notion u otra? | Define el formato de las fórmulas y del diagrama ([WEB20_ESTRUCTURA.md](web20/WEB20_ESTRUCTURA.md)) |
| A4 | ¿El informe vale 5 puntos (título de la rúbrica) o 4 (subtítulo «Video-Blog… sobre 4 puntos»)? | Contradicción en la guía |
| A5 | ¿Cuál es el grupo de proyecto de la Parte II, sus 4 letras y la secuencia asignada? | **No se deduce** del nombre del PDF («G9») ni del paralelo («Grupo 2») |
| A6 | (Parte II) ¿Acepta los momentos de Hu como descriptor alternativo, si se vieron en clase el 17 de noviembre? | La rúbrica pide uno «no profundizado en clase» |
| A7 | (Parte II) ¿Es obligatorio enviar video al bot? | Cambia el criterio 4 de 20 % a 10 % |

## B. Hardware

| # | Qué | Estado | Qué permite |
|---|---|---|---|
| B1 | Teléfono Android físico (ARM64), mejor si tiene OpenCL expuesto a las apps (`/vendor/etc/public.libraries.txt`) | No se ha conectado ninguno (`adb devices` vacío; `lsusb` sin dispositivo) | Cámara real, OpenCL móvil, benchmark del teléfono, estrangulamiento térmico, pruebas en arm64 y la toma del video |
| B2 | Webcam para el escritorio | No existe `/dev/video*` | Demostración en vivo del escritorio con una escena real |
| B3 | Cable USB **de datos** | — | `adb` |

## C. Del estudiante

| # | Acción |
|---|---|
| C1 | Completar autores y grupo en [INFORME_PARTE_I.md](INFORME_PARTE_I.md) |
| C2 | Completar la declaración de uso de IA: otras herramientas usadas y aportes propios (qué revisó, ejecutó o cambió) |
| C3 | Revisar y aprobar el borrador del informe |
| C4 | Grabar el video en inglés con [VIDEO_GUION_EN.md](video/VIDEO_GUION_EN.md) (tomas marcadas como RECORD y PENDING: PHONE) |
| C5 | Practicar la defensa con [BANCO_PREGUNTAS_SUSTENTACION.md](BANCO_PREGUNTAS_SUSTENTACION.md) y la respuesta personal H4 |
| C6 | Decidir si el repositorio privado se comparte con el docente o se entrega un paquete |
| C7 | Subir a AVAC con margen (por ejemplo, el 28 o 29 de noviembre). En el Boletín 2 hubo 22 minutos de retraso |
| C8 | Revisar la Etapa 5 y decidir su commit; no hay merge ni push |

## D. Técnicos que esperan al teléfono (protocolo en [GUIA_DEMOSTRACION.md](GUIA_DEMOSTRACION.md))

1. Leer `public.libraries.txt` y la línea de logcat `cv::ocl::haveOpenCL()=… useOpenCL()=…`.
2. Instalar `app-arm64-v8a-debug.apk` y ejecutar `connectedDebugAndroidTest` (11 pruebas) en arm64.
3. Benchmark de la app con el teléfono frío y caliente. Si hay OpenCL, revisar el perfil por etapa para ver qué cae a la CPU.
4. Registro de 10 minutos con CPU y 10 con OpenCL. Graficarlo con `docs/graficas_etapa4.py`. Agregar `dumpsys meminfo`.
5. Capturas y `screenrecord` para el informe y el video.
6. Reemplazar todos los **[PENDIENTE: teléfono]** del informe con las mediciones reales.

## E. Hecho en la Etapa 5 (ya no pendiente)

- Peso del kernel DoG (escritorio y Android) con T45.
- % de CPU del proceso en Android.
- APK por ABI.
- 45 de 45 pruebas de escritorio (OpenCV 4.14 y 5.0) y 11 de 11 instrumentadas.
- Borrador del informe con referencias verificadas, estructura Web 2.0, guion del video en inglés y traducción, guía de demostración y banco de preguntas.
