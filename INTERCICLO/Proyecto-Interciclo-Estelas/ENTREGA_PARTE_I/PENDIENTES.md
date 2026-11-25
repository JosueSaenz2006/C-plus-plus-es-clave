# Pendientes que dependen del profesor, del hardware o del estudiante

> **Estado vigente (Etapa 6):** [REVISION_FINAL_PARTE_I.md](REVISION_FINAL_PARTE_I.md), secciones 1 y 4.
> Índice: [README.md](README.md) · Matriz: [MATRIZ_CUMPLIMIENTO_PARTE_I.md](MATRIZ_CUMPLIMIENTO_PARTE_I.md)

Estado al 21 de noviembre de 2026; lo del teléfono (B1 y D) se actualizó el 24 de noviembre de 2026. Ninguno de estos puntos se puede resolver desde el código. Nada de lo que sigue se supone ni se deduce.

## A. Confirmar con el profesor

| # | Pregunta | Por qué importa |
|---|---|---|
| A1 | ¿Qué día y a qué hora es la demostración en vivo de la Parte I («semana de revisión de exámenes interciclo»)? | Si es antes del 30 de noviembre, hay que adelantar la webcam y el ensayo (el teléfono ya está probado) |
| A2 | ¿Qué se sube a AVAC el 30 de noviembre: código, enlace al informe, enlace al video? | La actividad cierra el lunes 30 a las 23:59 (dato de AVAC al 20 de noviembre, no verificado en esta sesión) |
| A3 | ¿Qué herramienta Web 2.0 acepta: Google Sites, Notion u otra? | Define el formato de las fórmulas y del diagrama ([WEB20_ESTRUCTURA.md](web20/WEB20_ESTRUCTURA.md)) |
| A4 | ¿El informe vale 5 puntos (título de la rúbrica) o 4 (subtítulo «Video-Blog… sobre 4 puntos»)? | Contradicción en la guía |
| A5 | ¿Cuál es el grupo de proyecto de la Parte II, sus 4 letras y la secuencia asignada? | **No se deduce** del nombre del PDF («G9») ni del paralelo («Grupo 2») |
| A6 | (Parte II) ¿Acepta los momentos de Hu como descriptor alternativo, si se vieron en clase el 17 de noviembre? | La rúbrica pide uno «no profundizado en clase» |
| A7 | (Parte II) ¿Es obligatorio enviar video al bot? | Cambia el criterio 4 de 20 % a 10 % |

## B. Hardware

| # | Qué | Estado | Qué permite |
|---|---|---|---|
| B1 | Teléfono Android físico (ARM64), mejor si tiene OpenCL expuesto a las apps (`/vendor/etc/public.libraries.txt`) | **Probado el 24/11/2026:** Samsung Galaxy A56 (Android 17), con la 1.2 y la 1.3. Funciona en la CPU: OpenCV no encontró un runtime OpenCL utilizable | **Hecho:** cámara real, benchmark y registros del teléfono (CPU) y estado térmico. **Sigue pendiente:** OpenCL móvil (hace falta otro teléfono que lo exponga), pruebas instrumentadas en arm64 y, si se quiere, la grabación de su pantalla para el video, sin rostros |
| B2 | Webcam para el escritorio | No existe `/dev/video*` | Demostración en vivo del escritorio con una escena real |
| B3 | Cable USB **de datos** | — | `adb` |

## C. Del estudiante

| # | Acción |
|---|---|
| C1 | Completar autores y grupo en [INFORME_PARTE_I.md](INFORME_PARTE_I.md) |
| C2 | Completar la declaración de uso de IA: otras herramientas usadas y aportes propios (qué revisó, ejecutó o cambió) |
| C3 | Revisar y aprobar el borrador del informe |
| C4 | Grabar el video en inglés con [VIDEO_GUION_EN.md](video/VIDEO_GUION_EN.md) (tomas marcadas como RECORD; la OPTIONAL: PHONE es opcional) |
| C5 | Practicar la defensa con [BANCO_PREGUNTAS_SUSTENTACION.md](BANCO_PREGUNTAS_SUSTENTACION.md) y la respuesta personal H4 |
| C6 | Decidir si el repositorio privado se comparte con el docente o se entrega un paquete |
| C7 | Subir a AVAC con margen (por ejemplo, el 28 o 29 de noviembre). En el Boletín 2 hubo 22 minutos de retraso |
| C8 | Comprobar a simple vista en vertical el ícono de ajustes del APK 1.3 final en el Galaxy A56, y autorizar el commit local de `feat/eco-boceto-camera-switch` (sin merge ni push) |

## D. Técnicos del teléfono (protocolo en [GUIA_DEMOSTRACION.md](GUIA_DEMOSTRACION.md); estado al 24 de noviembre de 2026, Samsung Galaxy A56)

1. **Hecho:** la biblioteca del APK estable se compiló sin OpenCL. La variante `WITH_OPENCL=ON` validó la Xclipse 540 y ocho comparaciones. [Diagnóstico y reproducción](evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md).
2. **Hecho en parte:** se instalaron los APK arm64 de la 1.2 y la 1.3 (incluido el APK final `78abac0d…12f0fc6d`). **Pendiente:** `connectedDebugAndroidTest` en arm64; en el teléfono solo se instaló Eco Boceto.
3. **Hecho, solo CPU:** un benchmark de la app 1.2 (640×480: 18,45 ms). No se comparó en frío y en caliente. Sin OpenCL no hay perfil por etapa con OpenCL.
4. **Hecho con la CPU:** registro de 13,4 min de la 1.2 y registros por cámara de la 1.3 inicial y de la 1.3 final (con memoria PSS antes y después de 10 cambios, y 4 cambios en la final sin recuperaciones falsas). Con OpenCL: imposible en el A56. **Pendiente:** graficar el registro con `docs/graficas_etapa4.py`.
5. **Hecho en parte:** capturas de la interfaz de la 1.2. La 1.3 no tiene imágenes, para no registrar a la persona con la cámara frontal. Queda pendiente la inspección visual en vertical del APK 1.3 final en el A56. Sin `screenrecord`: grabar la pantalla es opcional y sin rostros.
6. **Hecho:** el informe ya tiene las mediciones del teléfono (sección 9.6), sin marcas de pendiente del teléfono.

## E. Hecho en la Etapa 5 (ya no pendiente)

- Peso del kernel DoG (escritorio y Android) con T45.
- % de CPU del proceso en Android.
- APK por ABI.
- 45 de 45 pruebas de escritorio (OpenCV 4.14 y 5.0) y 11 de 11 instrumentadas.
- Borrador del informe con referencias verificadas, estructura Web 2.0, guion del video en inglés y traducción, guía de demostración y banco de preguntas.
