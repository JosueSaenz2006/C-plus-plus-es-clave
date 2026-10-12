# Resumen completo del proyecto: Ejemplo-0-Estructura-Básica-Proyecto-C++

> Volver al [README](../README.md). Este ejemplo es de la carpeta `CODIGO VLADIMIR/` (código del profesor) y es la base de todos los demás: muestra cómo se organiza un proyecto en C++. Los siguientes ejemplos, como el [Ejemplo-1 con OpenCV](../Conceptos/2.-OpenCV.md), usan la misma estructura. Mis propios ejercicios están en [CODIGO JOSUE](CODIGO%20JOSUE/INFO.md).

## 1. ¿Qué es este proyecto?

Este proyecto es un ejemplo muy básico de cómo se organiza un programa en C++ siguiendo una estructura modular y ordenada. La idea principal es separar:

- la parte principal del programa (`Principal.cpp`),
- la definición de la clase y sus métodos (`Utilidades.hpp`),
- la implementación real de esos métodos (`Utilidades.cpp`),
- y la compilación/ejecución usando un `Makefile`.

Se trata de una práctica inicial para aprender la estructura estándar de un proyecto C++ en el que se define una clase para reutilizar funciones.

En este caso, la clase `Utilidades` contiene un método llamado `serieFibonacci()`, que genera y muestra la secuencia de Fibonacci.

---

## 2. ¿Qué hace el programa en general?

Cuando se ejecuta el programa, hace lo siguiente:

1. crea un objeto de tipo `Utilidades`,
2. llama a `utilidades.serieFibonacci();`,
3. el método calcula la serie hasta un número determinado de elementos,
4. lo imprime en la consola,
5. el programa termina con `return 0;`.

El resultado visible es una secuencia numérica similar a:

`0 , 1 , 1 , 2 , 3 , 5 , 8 , 13 , ...`

Esto permite entender dos cosas importantes:

- cómo se usa una clase en C++,
- cómo se separan declaraciones e implementaciones para mantener el código más organizado.

---

## 3. Estructura de la carpeta

Dentro de la carpeta `Ejemplo-0-Estructura-Básica-Proyecto-C++` encontramos estos archivos:

- `Principal.cpp` -> programa principal o punto de entrada.
- `Utilidades.hpp` -> declaración de la clase `Utilidades` y sus funciones.
- `Utilidades.cpp` -> implementación concreta del método `serieFibonacci()`.
- `Makefile` -> instrucciones para compilar y ejecutar el proyecto.
- `vision.bin` -> archivo ejecutable compilado generado por el compilador.

La organización es muy típica en C++:

- `.hpp` o `.h` = cabecera o interfaz.
- `.cpp` = implementación o lógica.
- `Makefile` = automatiza compilación.

---

## 4. Explicación línea por línea de cada archivo

# Archivo: `Principal.cpp`

```cpp
#include "Utilidades.hpp"
```

- Esta línea incluye la cabecera `Utilidades.hpp`.
- Es decir, le dice al compilador: "necesito conocer la clase `Utilidades` y sus métodos antes de usarlos".
- La comilla doble `"..."` indica que el archivo está en el mismo directorio del proyecto.
- Si no se incluyera este archivo, el compilador no sabría qué es `Utilidades` ni qué es `serieFibonacci()`.

```cpp
int main(int argc, char *argv[]){
```

- Aquí empieza la función principal del programa.
- En C++, todo programa ejecutable debe tener una función `main`.
- `int` significa que la función devuelve un entero.
- `main` es el punto de entrada del programa.
- `argc` significa "argument count" (cantidad de argumentos).
- `argv` significa "argument values" (valores de los argumentos).
- Normalmente se usan para recibir parámetros desde la línea de comandos, aunque en este ejemplo no se usan realmente.

```cpp
     Utilidades utilidades;
```

- Esta línea crea un objeto llamado `utilidades` de la clase `Utilidades`.
- Es equivalente a decir: "instancio un objeto que tiene los métodos y atributos definidos en la clase".
- La variable `utilidades` se usa para acceder a los métodos públicos de la clase.

```cpp
     utilidades.serieFibonacci();
```

- Aquí se llama al método `serieFibonacci()` del objeto `utilidades`.
- La sintaxis `objeto.metodo()` significa que se ejecuta el comportamiento definido para ese método.
- En este caso, el método imprime la serie de Fibonacci en consola.

```cpp
     return 0;
```

- `return 0;` indica que el programa terminó correctamente.
- En C++, devolver `0` en `main` es la convención estándar para indicar éxito.
- Si el programa fallara, se podría retornar otro valor, pero `0` significa que todo salió bien.

```cpp
}
```

- Cierra la función `main`.
- Todo lo que está dentro de `{ ... }` pertenece a la función.

Resumen de `Principal.cpp`:

Este archivo hace solo tres cosas: crear el objeto, llamar al método y terminar. Es el punto de entrada del programa y actúa como coordinador que conecta la lógica del proyecto.

---

# Archivo: `Utilidades.hpp`

```cpp
#include <iostream> // Librería para entrada y salida de datos en consola
```

- Se incluye la librería estándar de entrada/salida.
- Permite usar `cout`, que es la instrucción para imprimir texto o números en consola.
- La parte `// ...` es un comentario de una sola línea.
- Comentarios sirven para explicar el código, pero no afectan la ejecución.

```cpp
#include <cstring>
```

- Esta línea incluye la librería `cstring`.
- Tiene funciones relacionadas con cadenas de caracteres, como copiar, comparar o manipular textos.
- En este ejemplo no se usa de forma directa, pero la clase podría requerirla o se incluye como parte del código base.

```cpp
using namespace std;
```

- Esta línea indica que se va a usar el espacio de nombres `std`.
- `std` contiene gran parte de las librerías estándar de C++ como `cout`, `cin`, `string`, etc.
- Gracias a esto, no es necesario escribir `std::cout` cada vez.

```cpp


class Utilidades{
```

- Declara la clase `Utilidades`.
- Una clase es una plantilla que define un tipo de objeto con atributos y métodos.
- Esta clase representa un conjunto de utilidades o funciones auxiliares del programa.

```cpp
     private:
          string code;
```

- Aquí comienza la sección privada de la clase.
- Los atributos `private` solo pueden ser usados dentro de la clase.
- `string code;` declara una variable llamada `code` que almacena una cadena de texto.
- En este ejemplo no se usa posteriormente, pero queda definida como parte del objeto.
- Es un ejemplo de encapsulamiento: se protege el dato para que no se modifique desde fuera de la clase.

```cpp
     public:
```

- Aquí empieza la parte pública de la clase.
- Todo elemento declarado aquí puede ser usado desde fuera de la clase.
- Es decir, `Principal.cpp` puede acceder a estos miembros.

```cpp
          int cont;
```

- Declara una variable pública llamada `cont`.
- Es un entero y puede ser accedido desde otros archivos si se tiene una instancia de la clase.
- No se usa en este ejemplo, pero es un atributo de la clase.

```cpp
          Utilidades();
```

- Declara el constructor de la clase.
- Un constructor es un método especial que se ejecuta automáticamente cuando se crea un objeto de esa clase.
- En este caso, el constructor `Utilidades()` se define más adelante en `Utilidades.cpp`.
- Es la forma de inicializar el objeto al crearlo.

```cpp
          void serieFibonacci(int = 17);
```

- Declara el método `serieFibonacci`.
- `void` significa que el método no devuelve ningún valor.
- Recibe un parámetro entero con valor por defecto `17`.
- La firma es: `serieFibonacci(int = 17)`.
- Esto significa que si se llama sin argumento, el programa usará automáticamente `17`.
- Es decir, `serieFibonacci();` y `serieFibonacci(17);` son equivalentes.

```cpp
};
```

- Cierra la definición de la clase.
- Todo lo contenido dentro de las llaves pertenece a la clase `Utilidades`.

Resumen de `Utilidades.hpp`:

Este archivo no ejecuta el programa; solo declara la estructura y los métodos que luego se implementan. Es la "contrato" o "interfaz" de la clase.

---

# Archivo: `Utilidades.cpp`

```cpp
#include "Utilidades.hpp"
```

- Incluye la cabecera `Utilidades.hpp`.
- Esto permite enlazar la implementación con la declaración realizada en el archivo de cabecera.
- Sin esta línea, el compilador no sabría qué es `Utilidades` ni de qué método se está implementando la lógica.

```cpp
Utilidades::Utilidades(){

}
```

- Aquí se define el constructor de la clase.
- `Utilidades::` significa "este método pertenece a la clase `Utilidades`".
- El constructor no tiene contenido dentro de sus llaves: `{}`.
- Eso significa que cuando se crea un objeto, no hace ninguna acción especial.
- La clase queda lista para ser usada, aunque no se inicializa ninguna variable en particular.

```cpp
void Utilidades::serieFibonacci(int total){
```

- Aquí se define el método `serieFibonacci`.
- `void` indica que no devuelve ningún valor.
- `int total` es el parámetro que determina cuántos números se mostrarán.
- `total` se usa como límite para el ciclo repetitivo.
- Cada vez que se llama a la función, se genera una serie con ese número de elementos.

```cpp
     int a = 0;
```

- Declara la variable `a` y la inicializa en `0`.
- En la secuencia de Fibonacci, el primer valor es 0.
- Esta variable representa el primer número de la sucesión.

```cpp
     int b = 1;
```

- Declara la variable `b` y la inicializa en `1`.
- En la secuencia de Fibonacci, el segundo valor es 1.
- `a` y `b` se usan para ir avanzando en la sucesión.

```cpp
     int c = -1;
```

- Declara la variable `c` y la inicializa en `-1`.
- Esta variable se usará para guardar la suma de `a + b`.
- El valor inicial `-1` no tiene significado matemático especial; solo sirve como valor inicial antes de asignar el primer cálculo.

```cpp
     cout << a << " , " <<  b;
```

- Imprime en consola los dos primeros valores de la serie de Fibonacci: `0` y `1`.
- `cout` es la salida estándar.
- `<<` se usa para enviar datos a la consola.
- La cadena `" , "` imprime una coma y un espacio para separar los números visualmente.

```cpp
     for(int i=0;i<total;i++){
```

- Inicia un ciclo `for`.
- La variable `i` comienza en `0`.
- La condición `i < total` indica que el ciclo debe repetir mientras `i` sea menor que el valor recibido como `total`.
- Después de cada iteración, `i++` aumenta el valor en 1.
- Este ciclo genera la serie hasta llegar al límite definido por `total`.

```cpp
          c = a+b;
```

- Calcula el siguiente número de la serie de Fibonacci.
- La suma de los dos valores anteriores produce el siguiente término.
- Ejemplo: si `a=0` y `b=1`, entonces `c=1`.

```cpp
          a = b; 
```
- Asigna el valor de `b` a `a`.
- Esto sirve para que `a` pase a ser el número anterior en la siguiente iteración.
- El comentario en el código no es necesario, pero el espacio después del punto y coma no afecta nada.

```cpp
          b = c;
```

- Asigna el valor de `c` a `b`.
- Ahora `b` se convierte en el nuevo valor actual de la serie.
- Con esto, se actualiza el estado para continuar la sucesión.

```cpp
          cout << " , " << c;
```

- Imprime el valor nuevo calculado `c` en consola.
- Se coloca una coma y un espacio antes del número para que la salida se vea ordenada.

```cpp
     }
```

- Cierra el ciclo `for`.
- Cuando la condición `i < total` deja de cumplirse, el ciclo termina.

```cpp
     cout << endl;
```

- Imprime un salto de línea al final de la secuencia.
- `endl` significa "end line" y hace que el cursor pase a la siguiente línea.
- Esto deja la consola más ordenada para la siguiente salida.

```cpp
}
```

- Cierra la función `serieFibonacci`.

Ahora, ¿qué hace este método concretamente?

Por ejemplo, si se llama con `total = 17`, el método genera y muestra una secuencia de Fibonacci de longitud 17, empezando desde 0 y 1. La salida sería algo así:

```cpp
0 , 1 , 1 , 2 , 3 , 5 , 8 , 13 , 21 , 34 , 55 , 89 , 144 , 233 , 377 , 610 , 987
```

Eso es exactamente lo que se observa en la práctica al ejecutar el programa.

---

# Archivo: `Makefile`

```make
all:
	g++ Utilidades.cpp Principal.cpp -o vision.bin
```

- `all:` define la tarea principal del proyecto.
- `g++` es el compilador de C++.
- `Utilidades.cpp Principal.cpp` son los archivos fuente que se compilan.
- `-o vision.bin` indica que el ejecutable resultante debe llamarse `vision.bin`.
- Esto significa que al ejecutar `make`, el compilador genera el archivo binario ejecutable.

```make
run:
	./vision.bin
```

- `run:` define otra tarea que ejecuta el programa compilado.
- `./vision.bin` indica que se debe correr el archivo ejecutable generado previamente.
- Es la forma más fácil de ejecutar el proyecto desde la terminal.

Resumen del `Makefile`:

Este archivo automatiza la compilación y la ejecución. Ahorran trabajo y evitan tener que escribir manualmente el comando largo del compilador cada vez.

---

## 5. ¿Cómo se compila y ejecuta este proyecto?

Desde la terminal, dentro de la carpeta del proyecto, se pueden usar estas instrucciones:

```bash
make
make run
```

### ¿Qué hace `make`?

- Compila los archivos fuente con `g++`.
- Produce un archivo ejecutable llamado `vision.bin`.

### ¿Qué hace `make run`?

- Ejecuta directamente el binario.
- Muestra la secuencia de Fibonacci en la terminal.

---

## 6. ¿Qué significa la salida del programa?

La salida esperada es algo como esto:

```cpp
0 , 1 , 1 , 2 , 3 , 5 , 8 , 13 , 21 , 34 , 55 , 89 , 144 , 233 , 377 , 610 , 987
```

Cada número es la suma de los dos anteriores:

- 0 + 1 = 1
- 1 + 1 = 2
- 1 + 2 = 3
- 2 + 3 = 5
- 3 + 5 = 8
- etc.

Así se construye la famosa sucesión de Fibonacci.

---

## 7. Relación entre todos los archivos

La relación es esta:

- `Principal.cpp` crea el objeto `Utilidades`.
- `Utilidades.hpp` declara la interfaz del objeto.
- `Utilidades.cpp` define la lógica del método que se va a ejecutar.
- `Makefile` compila y ejecuta todo.

En otras palabras:

1. `Principal.cpp` sabe que existe `Utilidades` porque incluye `Utilidades.hpp`.
2. `Utilidades.cpp` implementa el comportamiento real de la clase.
3. El `Makefile` une todo y genera el ejecutable final.

---

## 8. Objetivo didáctico del ejemplo

Este ejemplo es ideal para aprender:

- la estructura mínima de un programa en C++,
- uso de clases y objetos,
- separación entre declaración e implementación,
- compilación con `g++`,
- uso de `Makefile`,
- y la lógica simple de la serie de Fibonacci.

Es un proyecto base o tutorial, no un programa complejo, pero sí una introducción muy clara a cómo trabajar en C++ de forma ordenada.

---

## 9. Conclusión

El proyecto `Ejemplo-0-Estructura-Básica-Proyecto-C++` demuestra cómo se organiza un programa en C++ de manera correcta. Tiene una estructura modular muy útil para proyectos más grandes en el futuro. La clase `Utilidades` encapsula la lógica de una serie matemática, y el programa principal únicamente crea un objeto y lo usa.

Este ejemplo enseña la base fundamental de la programación orientada a objetos y la compilación en C++.
