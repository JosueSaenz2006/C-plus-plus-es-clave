# Ejercicio: Pirámide numérica (sin `if`, `while` ni `for`)

## 1. El patrón

Al multiplicar por 8 y sumar un dígito, aparece una pirámide:

```text
        1 x 8 + 1 = 9
       12 x 8 + 2 = 98
      123 x 8 + 3 = 987
     1234 x 8 + 4 = 9876
    12345 x 8 + 5 = 98765
   123456 x 8 + 6 = 987654
  1234567 x 8 + 7 = 9876543
 12345678 x 8 + 8 = 98765432
123456789 x 8 + 9 = 987654321
```

**Regla del ejercicio:** no se puede usar `if`, `while` ni `for`.

## 2. La fórmula

```text
n x 8 + (b + 1)
```

- `n`: el número de la izquierda (1, 12, 123, 1234, ...).
- `8`: siempre se mantiene igual en todas las filas.
- `b`: es un `int` que **empieza en 0**. Como se suma `b + 1`, la primera fila suma 1, la segunda 2, y así.

## 3. Cómo construir `n`

### Primera idea (descartada): una lista

`n` sería una lista `[1, 2, 3, 4, 5, 6, 7, 8, 9]` que se va recorriendo. Pero recorrerla pide un ciclo, y no se puede usar.

Además, hay que **pegar** los dígitos, no sumarlos:

```text
primero sea 1
luego sea 12      (no 1 + 2 = 3, sino 12)
luego 123
luego 1234
...
```

Cada vez, `n` **gana un dígito**.

### Idea final: multiplicar por 10 y sumar el siguiente dígito

Multiplicar por 10 corre el número un lugar a la izquierda y deja un 0 al final. Ahí se suma el dígito nuevo:

```text
 1 x 10 =   10  +  2  =   12
12 x 10 =  120  +  3  =  123
123 x 10 = 1230 +  4  = 1234
```

En letras:

```text
a = 1
a x 10 = c
c + 2  = d
d      = n       (el nuevo n que entra en  n x 8 + (b+1))
```

Como `b` ya cuenta las filas, el dígito que se agrega es el que sigue al que se está sumando: **`b + 2`**. Entonces:

```text
nuevo n = n x 10 + (b + 2)
```

Prueba con `n = 12` y `b = 1`: `12 x 10 + 3 = 123`. ✔

## 4. Cómo repetir sin ciclos: recursión

Sin `for` ni `while`, la fila se **llama a sí misma** con el nuevo `n` y el nuevo `b`:

```text
fila(1, 0)
  └─ imprime 1 x 8 + 1 = 9
     fila(12, 1)
       └─ imprime 12 x 8 + 2 = 98
          fila(123, 2)
            └─ ...
```

### Cómo parar sin `if`: operador ternario

```cpp
(condicion) ? hacer_esto : hacer_nada;
```

Es una expresión, no una instrucción `if`. Como la función es `void`, "no hacer nada" se escribe `(void)0`.

### Cuándo parar: `b < 8`

La última fila es la de `b = 8` (`123456789 x 8 + 9`). En esa fila ya no hay que llamar otra vez, por eso la condición es `b < 8` y no `b < 9`.

### Seguimiento a mano

| Llamada | `n` | `b` | Imprime | ¿`b < 8`? | Siguiente `n` = `n*10 + (b+2)` |
|---|---|---|---|---|---|
| 1 | 1 | 0 | `1 x 8 + 1 = 9` | sí | 1·10 + 2 = 12 |
| 2 | 12 | 1 | `12 x 8 + 2 = 98` | sí | 12·10 + 3 = 123 |
| 3 | 123 | 2 | `123 x 8 + 3 = 987` | sí | 123·10 + 4 = 1234 |
| ... | ... | ... | ... | ... | ... |
| 9 | 123456789 | 8 | `123456789 x 8 + 9 = 987654321` | **no** | termina |

## 5. El código

El programa está separado en archivos, como en el Ejemplo-0 del profe:

| Archivo | Para qué sirve |
|---|---|
| `Utilidades.hpp` | Declara la clase `Utilidades` y el método `fila` (con valores por defecto `n = 1`, `b = 0`). |
| `Utilidades.cpp` | Implementa `fila`. Aquí está la lógica. |
| `Principal.cpp` | El `main`: crea el objeto y llama `utilidades.fila();`. |
| `Makefile` | `make` compila y genera `vision.bin`; `make run` lo ejecuta. |

La lógica (`Utilidades.cpp`):

```cpp
void Utilidades::fila(int n, int b){
     cout << n << " x 8 + " << (b + 1) << " = " << (n * 8 + (b + 1)) << endl;

     (b < 8) ? fila(n * 10 + (b + 2), b + 1) : (void)0;
}
```

Línea por línea:

1. `cout << n << " x 8 + " << (b + 1) << " = " << (n * 8 + (b + 1))` imprime la fila con la fórmula `n x 8 + (b+1)`.
2. `(b < 8) ? ... : (void)0;` es el corte de la recursión: si `b < 8` se llama otra vez; si no, no hace nada.
3. `fila(n * 10 + (b + 2), b + 1)` es la llamada siguiente: `n` gana un dígito y `b` sube en 1.

### Sintaxis que se aprendió con este ejercicio

- **Valores por defecto** (`int n = 1, int b = 0`): se escriben **solo en el `.hpp`**, no en el `.cpp`. Por eso `utilidades.fila();` funciona sin argumentos.
- **`Utilidades::fila`**: el `Utilidades::` en el `.cpp` indica que el método pertenece a la clase.
- **Guardas de inclusión** (`#ifndef` / `#define` / `#endif`): evitan errores si el `.hpp` se incluye más de una vez.
- **Error `class "Utilidades" has no member "fila"`**: significa que el método no está declarado en el `.hpp`. El `.cpp` solo implementa lo que el `.hpp` ya anunció.
- **Operador ternario**: `condición ? valor_si_verdadero : valor_si_falso`.

## 6. Cómo ejecutarlo

```bash
make
make run
```

Salida (comprobada):

```text
1 x 8 + 1 = 9
12 x 8 + 2 = 98
123 x 8 + 3 = 987
1234 x 8 + 4 = 9876
12345 x 8 + 5 = 98765
123456 x 8 + 6 = 987654
1234567 x 8 + 7 = 9876543
12345678 x 8 + 8 = 98765432
123456789 x 8 + 9 = 987654321
```

## 7. Límite a tener en cuenta

La última fila llega a 987 654 321, que cabe en un `int` (máximo ≈ 2 147 483 647). Si se extendiera más allá de 9 dígitos, el `int` se desbordaría y habría que usar `long long`.
