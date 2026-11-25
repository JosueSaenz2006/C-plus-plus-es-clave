# Estructura publicable del informe (herramienta Web 2.0)

> Volver a [INFORME_PARTE_I.md](../INFORME_PARTE_I.md) · [Índice de entregables](../README.md)

La guía pide «un informe empleando una herramienta Web 2.0 o similar». **Todavía no se publica nada.**
- **Plataforma:** está pendiente de que el docente confirme cuál acepta. Ninguna de las opciones de abajo se da por válida antes de eso.
- **Contenido:** está listo en Markdown en `INFORME_PARTE_I.md`. Esta página indica cómo repartirlo en páginas y qué figuras van en cada una.

## 1. Opciones de plataforma (por confirmar con el docente)

| Plataforma | Fórmulas | Diagrama Mermaid | Video | Privacidad | A verificar |
|---|---|---|---|---|---|
| Google Sites | No las escribe en LaTeX: van como imagen | Va como imagen exportada | Inserta YouTube o Drive | Se puede publicar solo para la institución | Si el docente lo acepta; cuenta institucional |
| Notion | Bloques de ecuación (LaTeX) | Los bloques de código `mermaid` se dibujan como diagrama | Inserta YouTube o archivo | Página pública con «Share to web» | Si el docente lo acepta; si exige un sitio y no una página |
| GitHub Pages | Hace falta configurar MathJax | Hace falta configurarlo | Enlace o inserción | Para un repositorio **privado**, GitHub cobra; el repositorio actual es privado | Si se puede publicar el código; costo |

Las capacidades de la tabla son las que publica cada plataforma. Hay que comprobarlas al publicar.

**Recomendación:** preguntar primero al docente. Si acepta cualquiera, **Notion** es la que menos trabajo de conversión necesita (fórmulas y Mermaid nativos). **Google Sites** exige exportar las fórmulas y el diagrama como imágenes.

## 2. Mapa del sitio

| Página | Contenido (sección del informe) | Figuras |
|---|---|---|
| 1. Inicio | Título, autores, resumen y *abstract*, video-blog incrustado, enlace al código | `resultados/etapa1_original_referencia_boceto_t100.png` |
| 2. Problema y objetivos | Secciones 1 a 3 | — |
| 3. Diseño del efecto | Secciones 7.1 a 7.4: eco, filtros, kernel DoG, peso g, trazo | `resultados/etapa1_kernel_dog_k11.png`, `resultados/etapa1_filtros_sin_con.png`, `resultados/etapa1_copias_alfa60.png`, `resultados/etapa5/T45_trazo_peso_0.5_1.0_2.0.png` |
| 4. Arquitectura | Sección 5 (diagrama) y tabla de capas | Figura 1 (Mermaid; exportar a PNG si la plataforma no la dibuja) |
| 5. Implementación: CPU y OpenCL | Sección 8.1 y metodología (6) | — |
| 6. Implementación: VTK | Sección 8.3 | `resultados/etapa3/captura_pantalla_prisma_intel.png`, `resultados/etapa3/captura_pantalla_plano_nvidia_prime.png`, `resultados/etapa3/T37_pinhole_35.png` |
| 7. Implementación: Android | Sección 8.4 | `resultados/etapa4/emulador/03_etapas.png`, `resultados/etapa5/emulador/01_estelas_cpu.png`, `resultados/etapa5/emulador/03_control_peso_dog_30.png`. Rotular **«emulador»**; las cifras del teléfono, **«teléfono»** |
| 8. Resultados | Secciones 9.1 a 9.7 | `resultados/etapa2/grafica_fps_por_resolucion.png`, `grafica_carga_kernel_bilateral.png`, `grafica_memoria_por_modo.png`, `grafica_uso_gpu_benchmark.png`, `T26_cpu_opencl_diferencia_x50.png`; `resultados/etapa3/grafica_latencia_con_y_sin_vtk.png`; `resultados/etapa5/emulador/grafica_registro_cpu_emulador.png` |
| 9. Discusión y limitaciones | Secciones 10 y 11 | — |
| 10. Conclusiones | Secciones 12 y 13 | — |
| 11. Uso de IA | Sección 14 y anexo C | — |
| 12. Referencias | Lista IEEE con DOI | — |

**Videos existentes que se pueden enlazar:**
- `resultados/etapa1_demo_eco.mp4` (escena sintética);
- `resultados/etapa3/vista3d_prisma_pantalla.mp4` (ventana VTK real);
- `resultados/etapa3/vista3d_prisma_demo_fuera_de_pantalla.mp4`;
- `resultados/demo_comparacion.mp4` (modo siluetas del interciclo).

## 3. Texto alternativo de las figuras principales (accesibilidad)

| Figura | Texto alternativo |
|---|---|
| `etapa1_original_referencia_boceto_t100.png` | «Tres paneles: fotograma original, eco de 5 capas sin boceto y eco de bocetos a lápiz con trazos negros sobre papel blanco» |
| `etapa1_kernel_dog_k11.png` | «Kernel DoG de 11×11 como imagen: centro claro (positivo) rodeado de un anillo oscuro (negativo)» |
| `grafica_fps_por_resolucion.png` | «FPS de CPU y OpenCL a 640×480, 1280×720 y 1920×1080: OpenCL entre 6,7 y 9,5 veces más rápido con los valores por defecto» |
| `grafica_memoria_por_modo.png` | «RAM y VRAM del proceso: la CPU usa unos 104 MB de RAM y nada de la GPU; OpenCL usa 272 MB de RAM y 146 MB de VRAM» |
| `grafica_latencia_con_y_sin_vtk.png` | «Latencia del bucle con y sin VTK: con PRIME la NVIDIA llega a 72 FPS reales, frente a 25 FPS cuando dibuja la Intel» |
| `03_etapas.png` | «App Android en el emulador con las nueve etapas del boceto en una cuadrícula de 3 por 3» |

## 4. Lista de comprobación antes de publicar

- [ ] El docente confirmó la plataforma.
- [ ] Autores y grupo completos; sin correos personales ni datos de terceros.
- [ ] Ninguna captura con rostros sin consentimiento expreso. Las capturas del interciclo con el rostro del estudiante están fuera de git.
- [ ] Todo resultado del emulador dice «emulador». Nada se presenta como teléfono si no lo es.
- [ ] Los resultados del teléfono (Galaxy A56, solo CPU) van rotulados como teléfono y separados de los del emulador; no se afirma aceleración por GPU en el móvil.
- [ ] La declaración de uso de IA está completa: la parte que debe completar el estudiante.
- [ ] Las referencias están en formato IEEE con DOI. Si se agrega alguna nueva, comprobarla antes.
- [ ] El video-blog está publicado (por ejemplo, como «no listado») y probado desde una sesión sin iniciar.
- [ ] Los enlaces a resultados y código funcionan. El repositorio es privado: decidir si se da acceso o se sube un paquete.
- [ ] Las fórmulas y el diagrama se ven bien en la plataforma (en Google Sites, como imágenes).

## Contenido definitivo por página (Etapa 6, sin publicar)

**Plataforma recomendada, pendiente de que el docente la acepte:**
- **Notion:** ecuaciones KaTeX, bloques de código, tablas, imágenes, video incrustado y archivos descargables; la publicación web la controla el estudiante.
- **Alternativa más fiel al Markdown:** GitHub Pages con MkDocs, pero exige un repositorio público.
- **Google Sites:** no tiene ecuaciones ni bloques de código nativos.
- Ninguna dibuja Mermaid: se usa la figura 1 en PNG.

| Página | Secciones del informe | Figuras y tablas | Video |
|---|---|---|---|
| 1. Inicio | Resumen, Abstract, §1–§3 | — (portada sugerida: figura 4) | `etapa1_demo_eco.mp4` |
| 2. Diseño del efecto | §4 y §7 | Figuras 2–5; tablas 2 y 3 | — |
| 3. Arquitectura e implementación | §5, §6, §8.1 y §8.2 | Figura 1; tablas 1 y 4 | — |
| 4. Benchmark CPU frente a OpenCL | §9.1–§9.4 y §10 | Figuras 7–10; tablas 5, 6 y 10 | Toma 4 del storyboard |
| 5. Visualización 3D | §8.3 y §9.5 | Figuras 6 y 11; tabla 7 | `vista3d_prisma_pantalla.mp4` |
| 6. Android | §8.4 y §9.6 | Figuras 12 y 13 con el rótulo **EMULADOR**; tabla 8 (emulador) y tabla 8b (**TELÉFONO** Galaxy A56, solo CPU) | Toma 6: imágenes del emulador; el teléfono está medido, pero su pantalla no se grabó |
| 7. Video-blog en inglés | — | — | **Pendiente de grabar** |
| 8. Pruebas, limitaciones y conclusiones | §9.7 y §11–§13 | Tabla 9 | — |
| 9. Referencias y uso de IA | §14, referencias y anexos | Tablas 11 y 12 | — |

**Al importar:**
- las páginas ya divididas están en `web20/paginas/` y, con sus imágenes, en `web20/importar_notion.zip` (en Notion: «Importar», Markdown); se rehacen con `python3 docs/preparar_paquete_parte1.py`;
- revisar a mano las ecuaciones y los pies de figura;
- subir las imágenes desde `ENTREGA_PARTE_I/figuras/`;
- no compartir el enlace público sin autorización.
