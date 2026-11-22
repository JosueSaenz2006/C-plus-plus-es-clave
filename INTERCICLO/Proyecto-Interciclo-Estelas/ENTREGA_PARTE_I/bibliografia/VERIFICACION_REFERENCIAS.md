# Verificación individual de las 19 referencias

Hecha el 21 de noviembre de 2026 en la Etapa 6. DOI: registro de la API de Crossref (`api.crossref.org/works/<DOI>`) y BibTeX de `doi.org`. URL: respuesta HTTP y título de la página. Ningún dato se tomó de memoria.

| Ref. | Autores (Crossref) | Año | Fuente, vol.(núm.), págs. | Resultado | Pertinencia y uso en el informe |
|---|---|---|---|---|---|
| [1] | C. Tomasi; R. Manduchi | 1998 (Crossref sin fecha; evento ICCV-98, catálogo IEEE 98CH36271) | Sixth International Conference on Computer Vision (IEEE Cat. No.98CH36271) () 839-846 | DOI `10.1109/ICCV.1998.710815` resuelve; título, autores y páginas coinciden. | Filtro bilateral (§4, §7.2) |
| [2] | D. Marr; E. Hildreth | 1980 | Proceedings of the Royal Society of London. Series B. Biological Sciences 207(1167) 187-217 | DOI `10.1098/rspb.1980.0020` resuelve; título, autores y páginas coinciden. | LoG/DoG y razón 1,6 (§4, §7.3) |
| [3] | Holger Winnemöller; Jan Eric Kyprianidis; Sven C. Olsen | 2012 | Computers & Graphics 36(6) 740-753 | DOI `10.1016/j.cag.2012.03.004` resuelve; título, autores y páginas coinciden. | DoG para estilizar (§4) |
| [4] | John E. Stone; David Gohara; Guochun Shi | 2010 | Computing in Science & Engineering 12(3) 66-73 | DOI `10.1109/MCSE.2010.69` resuelve; título, autores y páginas coinciden. | Estándar OpenCL (§4) |
| [5] | Kari Pulli; Anatoly Baksheev; Kirill Kornyakov; Victor Eruhimov | 2012 | Communications of the ACM 55(6) 61-69 | DOI `10.1145/2184319.2184337` resuelve; título, autores y páginas coinciden. | OpenCV en tiempo real, GPU y móviles (§4). Se retiró como cita de la T-API: el artículo es de 2012 y la T-API (UMat) llegó con OpenCV 3.0 |
| [6] | Richard Hartley; Andrew Zisserman | 2004 | Cambridge University Press () | DOI `10.1017/CBO9780511811685` resuelve; título, autores y páginas coinciden. 2.ª ed. confirmada en la página de Cambridge. | Pinhole y [R|t] (§4, §8.3) |
| [7] | Richard Szeliski | 2022 | Texts in Computer Science () | DOI `10.1007/978-3-030-34372-9` resuelve; título, autores y páginas coinciden. 2.ª ed.: la 1.ª es de 2011 (DOI 10.1007/978-1-84882-935-0). | Formación de imagen y filtros (§4) |
| [8] | Stephen M. Pizer; E. Philip Amburn; John D. Austin; Robert Cromartie; Ari Geselowitz; Trey Greer; Bart ter Haar Romeny; John B. Zimmerman; Karel Zuiderveld | 1987 | Computer Vision, Graphics, and Image Processing 39(3) 355-368 | DOI `10.1016/S0734-189X(87)80186-X` resuelve; título, autores y páginas coinciden. 9 autores: «et al.» es correcto en IEEE. | AHE/CLAHE (§4) |
| [9] | Karel Zuiderveld | 1994 | Graphics Gems () 474-485 | DOI `10.1016/B978-0-12-336156-1.50061-6` resuelve; título, autores y páginas coinciden. Libro: *Graphics Gems IV* (ISBN 9780123361561). | CLAHE (§4) |
| [10] | T. Huang; G. Yang; G. Tang | 1979 | IEEE Transactions on Acoustics, Speech, and Signal Processing 27(1) 13-18 | DOI `10.1109/TASSP.1979.1163188` resuelve; título, autores y páginas coinciden. | Mediana (§4) |
| [11] | Robert M. Haralick; Stanley R. Sternberg; Xinhua Zhuang | 1987 | IEEE Transactions on Pattern Analysis and Machine Intelligence PAMI-9(4) 532-550 | DOI `10.1109/TPAMI.1987.4767941` resuelve; título, autores y páginas coinciden. | Morfología (§4) |
| [12] | Marcus D. Hanwell; Kenneth M. Martin; Aashish Chaudhary; Lisa S. Avila | 2015 | SoftwareX 1-2() 9-12 | DOI `10.1016/j.softx.2015.04.001` resuelve; título, autores y páginas coinciden. | Render de VTK con OpenGL (§4) |
| [13] | Khronos Group | — | Página oficial | HTTP 200; título «OpenCL - The Open Standard for Parallel Programming of Heterogeneous Systems» | Estándar OpenCL (§4) |
| [14] | OpenCV | — | Documentación 4.x y opencv.org/opencl | HTTP 200 las dos; títulos «OpenCV: OpenCL support» y «OpenCL - OpenCV» | T-API (§4) |
| [15] | OpenCV | — | Documentación 4.x | HTTP 200; «OpenCV: 3D Visualizer» | Módulo `viz` (§4) |
| [16] | Android Developers | — | Guía oficial | HTTP 200; «JNI tips» | JNI (§4) |
| [17] | Android Developers | — | Guía oficial | HTTP 200; «<uses-native-library>» | `libOpenCL.so` desde Android 12 (§4) |
| [18] | V. Robles Bykbaev | 2026 | Guía del docente (PDF) | Título copiado del encabezado de la guía: «Formato de guía de proyecto integrador», práctica 2-2. **Corregido:** el título anterior estaba incompleto | Requisitos del proyecto (§1); **antes no se citaba en el texto** |
| [19] | V. Robles Bykbaev («vlarobbyk») | 2026 | Tutorial del docente (PDF) | Título interno «Visión por computador en Android con OpenCV y OpenCL: guía práctica de desarrollo con C++ y Python», versión 1.1. **Corregido:** se citaba con el nombre del archivo («... v1.0») | Integración Android (§4); **antes no se citaba en el texto** |

Las 19 referencias aparecen citadas en el texto del informe. El BibTeX está en [`referencias.bib`](referencias.bib).
