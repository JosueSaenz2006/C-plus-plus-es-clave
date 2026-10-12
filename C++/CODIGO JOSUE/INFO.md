# Código de Josue

> Volver al [README](../../README.md). Aquí van **mis propios ejercicios** de C++, separados de los ejemplos del profesor (que están en `../CODIGO VLADIMIR/`).

Todos usan la misma estructura del Ejemplo-0 (ver [../info.md](../info.md)): `Principal.cpp`, `Utilidades.hpp`, `Utilidades.cpp` y un `Makefile`.

## Ejercicios

| Ejercicio | Qué hace | Notas |
|---|---|---|
| [CodigoPiramide](C-plus-plus-es-clave/CodigoPiramide/piramide.md) | Imprime la pirámide `1 x 8 + 1 = 9` hasta `123456789 x 8 + 9 = 987654321` sin usar `if`, `while` ni `for` | Recursión y operador ternario |

## Cómo agregar un ejercicio nuevo

1. Copiar la carpeta de un ejercicio anterior como plantilla.
2. Cambiar el método en `Utilidades.hpp` y `Utilidades.cpp`, y la llamada en `Principal.cpp`.
3. Compilar con `make` y ejecutar con `make run`.
4. Escribir la lógica en un `.md` dentro de la carpeta del ejercicio y añadirlo a la tabla de arriba.
