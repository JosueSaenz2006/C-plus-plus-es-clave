# Estelas temporales de bocetos con un kernel DoG propio: pipeline dual CPU/OpenCL, visualización 3D con VTK y aplicación Android nativa

**Proyecto Integrador, Parte I (interciclo): efectos visuales avanzados, multiplataforma y benchmarking OpenCL**
Visión Artificial · Carrera de Computación · Universidad Politécnica Salesiana, Cuenca · Docente: Ing. Vladimir Robles Bykbaev · Período octubre 2026 – febrero 2027

Autores: **[COMPLETAR: nombres del grupo]** · Grupo de proyecto: **[POR CONFIRMAR con el docente]** · Código: carpeta `Proyecto-Interciclo-Estelas/`, rama `feat/eco-boceto-camera-switch` (Etapa 6 en `feat/integrador-etapa6-cierre-parte1`)


---

## Resumen

Este trabajo presenta un efecto artístico propio para video en tiempo real. Cada fotograma se convierte en un **boceto a lápiz** y se combina con sus fotogramas anteriores para dejar una **estela temporal** del movimiento.

El boceto aplica cuatro filtros: CLAHE, mediana, bilateral y dilatación. Los bordes salen de un **kernel de diferencia de gaussianas (DoG) propio del proyecto**, que se aplica con `cv::filter2D` y tiene tamaño y peso ajustables en tiempo real. La estela es una suma ponderada de N capas separadas Δ fotogramas.

El mismo código C++ se compila dos veces, una con `cv::Mat` (CPU) y otra con `cv::UMat` (T-API de OpenCL). En un portátil con una RTX 3060, el pipeline OpenCL es entre **6,7× y 14,0× más rápido** que la CPU más rápida, con las transferencias incluidas, y su salida es equivalente (MAE de 0,010 a 0,019 niveles de 255 frente a la CPU sin IPP).

En el escritorio, el video procesado se muestra como **textura dinámica de un plano o de un prisma que gira** en `cv::viz` (VTK), con la proyección pinhole verificada a menos de 2,5 px. Con la NVIDIA dibujando por PRIME, la vista llega a 72 FPS de presentación (bucle completo, con vsync).

Una **aplicación Android nativa**, Eco Boceto, reutiliza el núcleo C++ por JNI. La versión estable obtuvo 31/31 pruebas instrumentadas en el emulador Android 16 y se probó en CPU en el Galaxy A56. Una compilación experimental habilitó OpenCL 3.0 en la Xclipse 540 y verificó 256/256 resultados de un kernel en la app. En ocho comparaciones pareadas, OpenCL aceleró el bilateral de diámetro 25 en ambas resoluciones, con un máximo de 2,36× a 1280×720. La CPU fue más rápida en los otros seis casos.

## Abstract

We present an original real-time video effect that turns each frame into a pencil sketch and blends it with previous frames to leave a temporal trail of the motion.

The sketch combines four filters (CLAHE, median, bilateral and dilation) with a custom difference-of-Gaussians (DoG) kernel applied through `cv::filter2D`; its size and weight can be changed at run time. The trail is a weighted sum of N layers spaced Δ frames apart.

The same C++ code is compiled for the CPU (`cv::Mat`) and for OpenCL through OpenCV's Transparent API (`cv::UMat`). On a laptop with an RTX 3060, the OpenCL pipeline is 6.7× to 14.0× faster than the fastest CPU configuration, transfers included, with equivalent output (MAE of 0.010 to 0.019 gray levels out of 255 against the CPU without IPP).

On the desktop, the processed video is mapped as a dynamic texture onto a plane or a rotating prism in `cv::viz` (VTK), with the pinhole projection verified within 2.5 px; with NVIDIA PRIME rendering, the full display loop reaches 72 FPS (vsync on).

A native Android app, Eco Boceto, reuses the C++ core through JNI. The stable build passed 31/31 instrumented emulator tests and ran on the CPU on a Samsung Galaxy A56. An experimental build enabled OpenCL 3.0 on its Xclipse 540 GPU and verified all 256 results of an in-app kernel. In eight paired comparisons, OpenCL sped up the diameter-25 bilateral workload at both resolutions, reaching 2.36× at 1280×720. The CPU was faster in the other six cases.

---

## 1. Introducción

La guía del proyecto [18] pide un efecto artístico de video en tiempo real, al estilo del videoclip *Take on Me* de a-ha, con estas condiciones:
- un **filtro propio**, distinto al de los demás grupos;
- al menos **cuatro filtros vistos en clase**;
- **dos implementaciones**: CPU con `cv::Mat` y GPU con la API transparente de OpenCL (`cv::UMat`);
- **controles para saturar la carga** y una **comparación medida de tiempos**;
- **visualización 3D con VTK** en el escritorio;
- una **aplicación móvil Android con C++ nativo y JNI**.

Nuestra propuesta combina dos ideas:
1. **Un boceto a lápiz por fotograma**, con bordes de un kernel DoG propio.
2. **Un eco temporal** de esos bocetos. Lo inspiró el efecto de copias translúcidas del video «Descubriendo mis habilidades» de Fernanfloo.

El resultado es una «estela de bocetos»: el sujeto en movimiento deja copias dibujadas cada vez más tenues. Es un pipeline artístico propio y no el *Sketch* básico de la figura 2 de la guía.

## 2. Problema

Un efecto así, a 30 FPS, enfrenta tres problemas:

1. **Costo computacional.** El boceto encadena filtros no lineales y una convolución de hasta 31×31. A 1280×720 con la carga máxima (k = 31, d = 25), la CPU más rápida tarda 62,5 ms por fotograma y OpenCV con IPP, 392,8 ms (tabla 5): los dos quedan lejos de los 33,3 ms que permite una cámara de 30 FPS.
2. **Portabilidad.** El mismo algoritmo debe correr en un PC con GPU discreta y en un teléfono con una GPU integrada que quizá ni siquiera expone OpenCL. Además, no hay que escribirlo dos veces.
3. **Medición honesta.** Para decir que la GPU acelera, hay que medir con condiciones comparables:
   - esperar a que terminen los kernels asíncronos;
   - separar las transferencias;
   - descartar el calentamiento;
   - comprobar que la GPU realmente trabaja.

## 3. Objetivos

**General.** Diseñar e implementar un efecto artístico propio de video en tiempo real con pipeline dual CPU/OpenCL, visualizado en 3D con VTK en el escritorio y portado a Android con JNI. El rendimiento se mide de forma reproducible.

**Específicos.**
1. Diseñar y justificar matemáticamente un kernel DoG propio, y combinarlo con CLAHE, mediana, bilateral y morfología.
2. Implementar el efecto una sola vez para `cv::Mat` y `cv::UMat`, con salida equivalente.
3. Medir tiempos (subida, núcleo y bajada), FPS, memoria y uso de la GPU, y permitir saturar la carga en vivo.
4. Proyectar el video procesado como textura dinámica sobre primitivas 3D en `cv::viz`, verificando la proyección pinhole.
5. Construir una app Android que use el mismo núcleo C++ por JNI y que detecte OpenCL sin suponerlo.
6. Validarlo todo con pruebas automáticas y documentar las limitaciones.

