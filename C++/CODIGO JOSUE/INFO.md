# Código de Josue

> Volver al [README](../../README.md). Aquí van **mis propios ejercicios** de C++, separados de los ejemplos del profesor (que están en `../CODIGO VLADIMIR/` y no se modifican). Procedencia detallada: [docs/CONTEXTO_ACADEMICO.md](../../docs/CONTEXTO_ACADEMICO.md).

Los ejercicios usan la estructura del Ejemplo-0 (ver [../info.md](../info.md)): `Principal.cpp`, `Utilidades.hpp`, `Utilidades.cpp` y un `Makefile`.

## Ejercicios

| Ejercicio | Qué hace | Origen | Notas |
|---|---|---|---|
| [CodigoPiramide](C-plus-plus-es-clave/CodigoPiramide/piramide.md) | Imprime la pirámide `1 x 8 + 1 = 9` hasta `123456789 x 8 + 9 = 987654321` sin usar `if`, `while` ni `for` | Lógica propia (cuaderno); código con asistencia de IA | Recursión y operador ternario |
| [Ejemplo-1-Adaptado-Analisis-Imagenes](Ejemplo-1-Adaptado-Analisis-Imagenes/README.md) | Mide ancho, alto y canales de una imagen o de un directorio y genera un CSV | Adaptación del Ejemplo-1 del docente, con asistencia de IA | Validaciones, argumentos de línea de comandos |

> **Nota sobre la ruta de `CodigoPiramide`:** vive dentro de una carpeta llamada `C-plus-plus-es-clave/`, un nombre heredado de cuando se clonó el repositorio dentro de sí mismo. Era un *gitlink* (un repositorio anidado sin `.gitmodules`) y Git ignoraba su contenido; ya es una carpeta normal. Se dejó la ruta como estaba para no romper enlaces. Un cambio futuro razonable sería moverlo a `CODIGO JOSUE/CodigoPiramide/` con `git mv`. Junto a él hay un archivo vacío `Codigo2`, reservado para un ejercicio nuevo.

## Cómo agregar un ejercicio nuevo

1. Copiar la carpeta de un ejercicio anterior como plantilla.
2. Cambiar el método en `Utilidades.hpp` y `Utilidades.cpp`, y la llamada en `Principal.cpp`.
3. Compilar con `make` y ejecutar con `make run`.
4. Escribir la lógica en un `.md` dentro de la carpeta del ejercicio y añadirlo a la tabla de arriba.

La guía completa, con la plantilla para documentar experimentos, está en [docs/GUIA_ENTORNO.md](../../docs/GUIA_ENTORNO.md#5-añadir-un-ejercicio-nuevo).
