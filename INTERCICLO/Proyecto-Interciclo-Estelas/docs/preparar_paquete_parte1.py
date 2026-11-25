#!/usr/bin/env python3
"""Organiza la Parte I sin publicar, borrar fuentes ni tocar archivos fuera de la entrega.
Ejecutar desde cualquier directorio: python3 docs/preparar_paquete_parte1.py.
"""
from pathlib import Path
import os, re, shutil
from collections import OrderedDict
RUTA_PERSONAL = re.compile(r'/(?:home|Users)/[^/\s`<>]+')
BINARIOS = {'.apk', '.aab', '.so', '.a', '.o', '.dylib', '.dll', '.jar', '.aar', '.dex', '.class', '.jks', '.keystore'}

P = Path(__file__).resolve().parent.parent
D = P / 'docs' / 'entrega'
O = P / 'ENTREGA_PARTE_I'
O.mkdir(exist_ok=True)
# Lo generado se rehace en cada ejecución: así no quedan copias viejas con otra numeración.
for sub in ('figuras', 'evidencias', 'codigo', 'video/evidencias'):
    shutil.rmtree(O / sub, ignore_errors=True)
mapping = {
    'INFORME_PARTE_I.md': 'INFORME_PARTE_I.md',
    'VIDEO_GUION_EN.md': 'video/VIDEO_GUION_EN.md',
    'VIDEO_GUION_ES.md': 'video/VIDEO_GUION_ES.md',
    'GUIA_DEMOSTRACION.md': 'GUIA_DEMOSTRACION.md',
    'WEB20_ESTRUCTURA.md': 'web20/WEB20_ESTRUCTURA.md',
    'BANCO_PREGUNTAS_SUSTENTACION.md': 'BANCO_PREGUNTAS_SUSTENTACION.md',
    'MATRIZ_CUMPLIMIENTO_PARTE_I.md': 'MATRIZ_CUMPLIMIENTO_PARTE_I.md',
    'PENDIENTES.md': 'PENDIENTES.md',
    'REVISION_FINAL_PARTE_I.md': 'REVISION_FINAL_PARTE_I.md',
    'SIMULACRO_SUSTENTACION.md': 'SIMULACRO_SUSTENTACION.md',
    'STORYBOARD_EN.md': 'video/STORYBOARD_EN.md',
    'GUION_VIDEO_FINAL_GRABACION.md': 'video/GUION_VIDEO_FINAL_GRABACION.md',
    'MANUAL_ESTUDIO_ECO_BOCETO_1_3.md': 'MANUAL_ESTUDIO_ECO_BOCETO_1_3.md',
}
docs = { (D / s).resolve(): O / t for s,t in mapping.items() }
images = OrderedDict()
copied = []
markdown_pendiente = {}
unresolved = []
def inside(path):
    try: return path.resolve().is_relative_to(P.resolve())
    except Exception: return False
def permitido(src):
    rel = src.relative_to(P)
    if src.suffix.lower() in BINARIOS or src.name in ('local.properties', 'build.gradle.orig', '.env'):
        return False
    if any(part.startswith('CONTEXTO_ESTUDIO_CHATGPT') for part in rel.parts):
        return False
    if any(part in ('telefono_fisico', 'telefono_fisico_1.3') for part in rel.parts):
        return src.suffix.lower() in {'.md', '.csv', '.txt'}
    return True

def copy(src, dst):
    if not src.is_file() or not inside(src) or not permitido(src):
        unresolved.append('No disponible: ' + str(src)); return False
    dst.parent.mkdir(parents=True,exist_ok=True)
    if src.resolve() != dst.resolve():
        shutil.copy2(src,dst)
    copied.append(dst)
    if src.suffix.lower() == ".md" and src.resolve() != dst.resolve():
        markdown_pendiente[dst] = src
    return True
def to_target(src):
    src=src.resolve()
    if src.is_relative_to(O.resolve()):
        return src
    if not src.exists() or not inside(src) or (src.is_file() and not permitido(src)):
        return None
    if src in docs:
        return docs[src]
    if src.name == 'README.md' and src.parent == D:
        return O / 'README.md'
    rel=src.relative_to(P.resolve())
    if src.suffix.lower() in ('.png','.jpeg','.jpg','.svg'):
        if src not in images:
            # nombre de origen (carpeta_archivo): la numeración de las figuras la lleva el informe
            images[src]= O / 'figuras' / '_'.join(rel.parts[-2:])
        return images[src]
    if src.suffix.lower() in ('.mp4','.avi','.webm'):
        return O / 'video' / 'evidencias' / src.name
    if rel.parts[0] in ('resultados',):
        return O / 'evidencias' / rel
    if rel.parts[0] == 'docs':
        return O / 'evidencias' / rel
    return O / 'codigo' / rel
def segmentos_markdown(body):
    return re.split(r'(?m)(^ *(?:`{3,}|~{3,})[^\n]*(?:\n|$))', body)

def update_links(body, origin, dest):
    pat=re.compile(r'\]\(([^)]+)\)')
    def fix(m):
        original=m.group(1)
        if original.startswith(('http://','https://','mailto:','#','data:')):
            return m.group()
        path, sep, fragment=original.partition('#')
        if not path or path.startswith('javascript:'):
            return m.group()
        src=(origin.parent / path).resolve()
        target=to_target(src)
        if target is None:
            unresolved.append('%s -> %s'%(origin.relative_to(P),original))
            return m.group()
        if src.is_dir():
            target.mkdir(parents=True,exist_ok=True)
        elif target not in copied:
            copy(src,target)
        return ']('+os.path.relpath(target,dest.parent).replace(os.sep,'/')+(sep+fragment if sep else '')+')'
    return "".join(pat.sub(fix, part) if i % 4 == 0 else part
                   for i, part in enumerate(segmentos_markdown(body)))
# Fuentes principales: solo textos y código propios. Excluye builds, SDKs y cachés.
root_names=['CMakeLists.txt','Principal.cpp','Utilidades.cpp','Utilidades.hpp','EcoBoceto.cpp',
            'EcoBoceto.hpp','Rendimiento.cpp','Rendimiento.hpp','Vista3D.cpp','Vista3D.hpp','README.md']
for n in root_names:
    copy(P/n,O/'codigo'/n)
copy(P/'tests/Pruebas.cpp',O/'codigo/tests/Pruebas.cpp')
# El CMake de la copia será realmente portable: la preferencia por una ruta HOME era solo
# una conveniencia local del estudiante, no un requisito de OpenCV.
portable_cmake=O/'codigo/CMakeLists.txt'
cm=portable_cmake.read_text(encoding='utf-8')
start=cm.index('set(OPENCV_414_DIR ')
end=cm.index('find_package(OpenCV REQUIRED',start)
cm=cm[:start]+'''# El OpenCV requerido se descubre en el equipo del evaluador.
# Para fijar una version: cmake -S . -B build -DOpenCV_DIR=/ruta/a/opencv4
'''+cm[end:]
portable_cmake.write_text(cm,encoding='utf-8')

for src in (P/'android').rglob('*'):
    if not src.is_file(): continue
    rel=src.relative_to(P)
    if any(x in rel.parts for x in ('build','.gradle','.cxx','.idea','captures','intermediates','.git')):
        continue
    if not permitido(src) or src.suffix == '.log':
        continue
    copy(src,O/'codigo'/rel)
for n in ('ETAPA2_OPENCL.md','ETAPA3_VTK.md','ETAPA4_ANDROID.md','FUNDAMENTO_TECNICO.md','CORRESPONDENCIA_CLASE.md','PRUEBAS.md','AUDITORIA_INTEGRADOR_COMPLETO.md','APP_ECO_BOCETO.md','DIAGNOSTICO_OPENCL_GALAXY_A56.md'):
    src=P/'docs'/n
    if src.exists(): copy(src,O/'evidencias/docs'/n)
for src,dest in docs.items():
    content=src.read_text(encoding='utf-8')
    # El primer párrafo del informe ya identifica explícitamente que es borrador, sin inventar resultados.
    content=update_links(content,src,dest)
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_text(content,encoding='utf-8')
    copied.append(dest)
# Capturas adicionales útiles para las demostraciones y comparaciones.
extras=[
 'resultados/etapa3/captura_pantalla_plano_nvidia_prime.png',
 'resultados/etapa3/T39_prisma_t120.png',
 'resultados/etapa4/emulador/02_original_y_estelas.png',
 'resultados/etapa4/emulador/10_benchmark_resultado.png',
 'resultados/etapa5/emulador/02_control_peso_dog_10.png',
 'resultados/etapa5/emulador/03_control_peso_dog_30.png',
 'resultados/etapa5/T45_trazo_peso_0.5_1.0_2.0.png',
 'resultados/etapa2/benchmark/benchmark.csv',
 'resultados/etapa2/benchmark/benchmark.md',
 'resultados/etapa2/benchmark/perfil_etapas.csv',
 'resultados/etapa2/benchmark_repeticion/benchmark.csv',
 'resultados/etapa2/nvidia_smi_monitor.csv',
 'resultados/etapa4/emulador/pruebas_instrumentadas_android16.xml',
 'resultados/etapa5/emulador/pruebas_instrumentadas_android16.xml',
 'resultados/etapa5/emulador/registro_20261121_165730.csv',
 'resultados/ctest.txt',
 'resultados/etapa1_demo_eco.mp4',
 'resultados/etapa3/vista3d_prisma_pantalla.mp4',
 'resultados/etapa3/vista3d_prisma_demo_fuera_de_pantalla.mp4',
 'resultados/app_eco_boceto/movimiento/camara_virtual_emulador_estelas.mp4',
 'resultados/app_eco_boceto/movimiento/secuencia_sintetica_estelas.mp4',
 'resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16.xml',
 'resultados/app_eco_boceto/emulador/pruebas_instrumentadas_android16_1.3.xml',
 'resultados/app_eco_boceto/telefono_fisico/README.md',
 'resultados/app_eco_boceto/telefono_fisico/registro_20261124_185633.csv',
 'resultados/app_eco_boceto/telefono_fisico/benchmark_20261124_190021/benchmark_android.csv',
 'resultados/app_eco_boceto/telefono_fisico/benchmark_20261124_190021/benchmark_android.md',
 'resultados/app_eco_boceto/telefono_fisico_1.3/README.md',
 'resultados/app_eco_boceto/telefono_fisico_1.3/registro_20261124_191811.csv',
 'resultados/app_eco_boceto/telefono_fisico_1.3/registro_20261124_195314.csv',
]
experimentales = P / 'resultados/app_eco_boceto/opencl_android_experimental'
extras += sorted(str(f.relative_to(P)) for f in experimentales.iterdir()
                 if f.is_file() and f.suffix in ('.csv', '.txt'))
for name in extras:
    src=P/name
    dest=to_target(src)
    if dest is not None and dest not in copied and src.is_file(): copy(src,dest)
# Resolver también las referencias de documentos que llegaron mediante otros enlaces.
while markdown_pendiente:
    dest, original = markdown_pendiente.popitem()
    body = update_links(original.read_text(encoding='utf-8'), original, dest)
    dest.write_text(body, encoding='utf-8')
# Conservar la referencia histórica. El paquete académico distribuye fuentes y evidencias.
(O/'.gitignore').write_text('apk/*.apk\n*.zip\n*.tar.gz\n',encoding='utf-8')
(O/'apk/README.md').write_text(
    '# Identidad del APK estable\n\n'
    'Eco Boceto 1.3 estable (ups.giiata.estelas) permanece en su rama y distribución original. '
    'ARM64 (27 716 802 bytes), SHA-256: 78abac0d1c3a57814de7271ee2fd3509d19985f733d8ae90b74609d112f0fc6d.\n\n'
    'Emulador x86_64 (63 535 673 bytes), SHA-256: 16fe20f2867e6b534db9dfd5921be3f0405097a2b71ed1854d0750369e4eb68e.\n\n'
    'La variante de revisión se construye desde las fuentes siguiendo la '
    '[guía de instalación](../GUIA_INSTALACION.md). Este paquete contiene fuentes y evidencias textuales, sin APK.\n',
    encoding='utf-8')
report=(D/'INFORME_PARTE_I.md').read_text(encoding='utf-8')
refs=report.split('## Referencias',1)[1].split('## Anexo A.',1)[0].strip()
(O/'bibliografia/REFERENCIAS.md').write_text(
    '# Bibliografía del informe Parte I\n\n'
    'Referencias del informe en formato IEEE. Verificación individual de las 19: VERIFICACION_REFERENCIAS.md. BibTeX: referencias.bib.\n\n'+refs+'\n',encoding='utf-8')
ai=report.split('## 14. Declaración de uso de inteligencia artificial',1)[1].split('## Referencias',1)[0].strip()
(O/'DECLARACION_USO_IA.md').write_text(
    '# Declaración de uso de inteligencia artificial\n\n'+ai+'\n',encoding='utf-8')
(O/'web20/PLAN_PUBLICACION.md').write_text('''# Propuesta de publicación Web 2.0 (no publicada)

**Recomendación condicionada:** Notion permite insertar ecuaciones, tablas, código, imágenes y video;
Google Sites facilita páginas públicas, pero puede requerir incrustar ecuaciones y código como recursos externos.
La plataforma debe ser confirmada con el profesor antes de publicar.

## Páginas
1. Inicio: problema, objetivos, responsables y cronología.
2. Diseño matemático: eco, pesos, DoG, CLAHE, mediana, bilateral y dilatación.
3. Arquitectura: diagrama de escritorio y Android, Mat/UMat/JNI/VTK.
4. Experimentos: dos corridas de benchmark, condiciones y gráficos con pies.
5. Visualización 3D: modelo pinhole, interacción y comparación Intel/PRIME.
6. Android: emulador estable, teléfono estable en CPU y Galaxy A56 experimental con OpenCL. Identificar cada origen.
7. Video-blog en inglés: incorporar solamente cuando esté grabado.
8. Referencias, uso de IA y archivos descargables.

**Importante:** No se publicó un sitio ni se verificó cómo se renderiza en Notion o Google Sites.
Usar INFORME_PARTE_I.md como contenido principal y WEB20_ESTRUCTURA.md como guía.
''',encoding='utf-8')
(O/'GUIA_INSTALACION.md').write_text('''# Reproducción portable de escritorio y Android

## Escritorio Linux
Requiere C++17, CMake, OpenCV (core, imgproc, highgui, videoio, imgcodecs); viz es opcional y requiere OpenCV compilado con VTK.
OpenCL requiere controlador y runtime OpenCL compatibles, no solamente que UMat compile.

Desde codigo/:
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j
    (cd build && ctest --output-on-failure -j4)

Modo cámara (requiere cámara conectada):
    ./build/vision.bin --opencl

Modo video de ejemplo: ./build/vision.bin /ruta/a/video.avi --opencl
Para forzar NVIDIA PRIME cuando su equipo lo permita:
    __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./build/vision.bin /ruta/a/video.avi --opencl

## Android
Requisitos: JDK 17 o superior (se usó el JBR de Android Studio), Android SDK con NDK 30.0.16248370 y CMake 3.22.1, y el OpenCV Android SDK 4.14, descargado aparte.
La [reproducción Android con OpenCL](evidencias/docs/DIAGNOSTICO_OPENCL_GALAXY_A56.md)
explica cómo generar un SDK independiente y aplicar la corrección Camera2 solo a esa copia.
Crear codigo/android/local.properties con sdk.dir apuntando al Android SDK y opencv.dir
al directorio sdk del OpenCV experimental. Usar Gradle 9.6.0 desde codigo/android.
El identificador de depuración de la variante es ups.giiata.estelas.opencl y se instala por separado.

## Evidencia y límites
El video de archivo y las pruebas sintéticas son alternativas para demostrar sin webcam, no sustituyen validación física.
El emulador Android 16 no expone OpenCL; no atribuirle aceleración GPU.
El Galaxy A56 se midió en CPU con la versión estable (§9.6) y con ambos backends en la variante experimental (§9.8).
''',encoding='utf-8')
# indice de evidencias, con origen transparente
lines=['# Índice de evidencias y procedencia','',
       'Los datos numéricos y capturas proceden de ejecuciones documentadas de las Etapas 1–5. '
       'Los resultados del teléfono físico (Samsung Galaxy A56) están en el informe, sección 9.6, y en evidencias/resultados/app_eco_boceto/.','',
       '| Archivo del paquete | Origen en el proyecto | Uso |','|---|---|---|']
def etiqueta(origen, defecto='Escritorio, prueba automática o diagrama'):
    # Cada evidencia dice de dónde viene: nada del emulador o sintético pasa por una prueba en un teléfono.
    if 'opencl_android_experimental' in origen:
        return '**EXPERIMENTAL**: diagnóstico, prueba o medición de cierre; ver el archivo para el entorno y la variante'
    if 'sintetica' in origen:
        return 'SECUENCIA SINTÉTICA de prueba, procesada por la capa nativa de la app en el emulador (no es una cámara)'
    if 'camara_virtual' in origen:
        return '**EMULADOR**: cámara virtual (escena simulada), app real, sin OpenCL (no es una cámara real ni un teléfono)'
    if 'emulador' in origen:
        return '**EMULADOR** Android 16 x86_64, sin OpenCL (no es un teléfono)'
    if 'telefono_fisico_1.3' in origen:
        return '**TELÉFONO** Samsung Galaxy A56 (Eco Boceto 1.3, solo CPU, sin OpenCL)'
    if 'telefono_fisico' in origen:
        return '**TELÉFONO** Samsung Galaxy A56 (Eco Boceto 1.2, solo CPU, sin OpenCL)'
    return defecto
for src,dest in images.items():
    if src==dest: origin='Diagrama generado durante Etapa 6'
    elif inside(src): origin=str(src.relative_to(P))
    else: origin='Origen por revisar'
    lines.append('| '+str(dest.relative_to(O))+' | '+origin+' | '+etiqueta(origin)+' |')
for name in extras:
    src=P/name
    if src.exists() and src.suffix not in ('.png','.jpg','.jpeg','.svg'):
        tar=to_target(src)
        if tar is not None: lines.append('| '+str(tar.relative_to(O))+' | '+name+' | '+etiqueta(name, 'Registro o video original')+' |')
lines += ['', 'Pruebas: codigo/tests/Pruebas.cpp; resultados sintéticos y CTest documentados en evidencias/docs/PRUEBAS.md.',
          'Resultados Android: emulador estable, Galaxy A56 estable en CPU (§9.6) y OpenCL experimental (§9.8).']
(O/'INDICE_EVIDENCIAS.md').write_text('\n'.join(lines)+'\n',encoding='utf-8')
(O/'README.md').write_text('''# Proyecto Integrador, Parte I — paquete de revisión (no entregado)

Filtro de estelas temporal con boceto DoG (C++17 / OpenCV), CPU/OpenCL, renderizado VTK y aplicación Android con JNI.

**ESTADO:** software y documentación preparados para revisión; **NO PUBLICADO NI ENTREGADO**.
Las evidencias del emulador, las sesiones históricas de CPU y la variante OpenCL del Galaxy A56 están identificadas por separado.
Hay marcadores [COMPLETAR] y [POR CONFIRMAR] que deben conservarse hasta tener datos ciertos.

## Abrir en este orden
1. INFORME_PARTE_I.md y MANUAL_ESTUDIO_ECO_BOCETO_1_3.md — informe y manual de sustentación.
2. INDICE_EVIDENCIAS.md — origen exacto de figuras y registros.
3. GUIA_INSTALACION.md y codigo/ — código fuente y recompilación portable.
4. GUIA_DEMOSTRACION.md y SIMULACRO_SUSTENTACION.md — preparación práctica.
5. video/VIDEO_GUION_EN.md, video/VIDEO_GUION_ES.md, video/STORYBOARD_EN.md y video/GUION_VIDEO_FINAL_GRABACION.md — guiones y producción.
6. web20/PLAN_PUBLICACION.md, web20/WEB20_ESTRUCTURA.md y web20/paginas/ — páginas listas para importar (importar_notion.zip, sin versionar); nada publicado.
7. bibliografia/REFERENCIAS.md, bibliografia/VERIFICACION_REFERENCIAS.md, bibliografia/referencias.bib y DECLARACION_USO_IA.md.
8. REVISION_FINAL_PARTE_I.md, PENDIENTES.md y MATRIZ_CUMPLIMIENTO_PARTE_I.md.

El paquete incluye fuentes, material académico previo y evidencias textuales del ensayo OpenCL. Excluye APK, SDK y bibliotecas compiladas.
''',encoding='utf-8')
# Suprimir el nombre del usuario en registros/copias de evidencia que procedían del equipo original.
# Solo se modifican copias, jamás los CSV/documentos fuente ni sus mediciones.
for f in O.rglob('*'):
    if not f.is_file() or f.suffix.lower() not in ('.md','.txt','.csv','.py','.json','.xml'):
        continue
    content=f.read_text(encoding='utf-8',errors='replace')
    sanitizado = RUTA_PERSONAL.sub(lambda _: '$HOME', content.replace('/home/<usuario>', '$HOME'))
    if sanitizado != content:
        f.write_text(sanitizado,encoding='utf-8')

import subprocess, sys
subprocess.run([sys.executable, str(P / 'docs' / 'web20_paginas.py')], check=True)  # páginas Web 2.0 del informe recién copiado

# Verificar enlaces de los documentos empaquetados; no comprobar URLs externas.
bad=[]
nlinks=0
for file in list(O.rglob('*.md')):
    text=''.join(segmentos_markdown(file.read_text(encoding='utf-8'))[::4])
    for url in re.findall(r'\]\(([^)]+)\)',text):
        if url.startswith(('http://','https://','mailto:','#')): continue
        path=url.split('#',1)[0]
        if not path: continue
        nlinks+=1
        if not (file.parent/path).exists():
            bad.append((str(file.relative_to(O)),url))
(O/'REVISION_ENLACES.txt').write_text('Enlaces locales comprobados: %d\nEnlaces no resueltos: %d\n'%(nlinks,len(bad))+
    ''.join('%s => %s\n'%x for x in bad),encoding='utf-8')
print('Archivos copiados:',len(copied),'| Figuras:',len(images),'| Enlaces locales:',nlinks,'| No resueltos:',len(bad))
for x in bad[:20]: print('NO RESUELTO',x)
print('Archivos inexistentes en orígenes:',len(unresolved))
for x in unresolved[:15]: print('ORIGEN',x)
if bad or unresolved:
    raise SystemExit('El paquete contiene enlaces u orígenes sin resolver')
if any(f.is_file() and f.suffix.lower() in BINARIOS for f in O.rglob('*')):
    raise SystemExit('El paquete contiene binarios excluidos')
