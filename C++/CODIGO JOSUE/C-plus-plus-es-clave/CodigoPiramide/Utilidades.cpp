#include "Utilidades.hpp"

Utilidades::Utilidades(){

}

// Imprime una fila de la pirámide:  n x 8 + (b+1) = resultado
// n = 1, 12, 123, ...   b = 0, 1, 2, ...  (b+1 es el dígito que se suma)
void Utilidades::fila(int n, int b){
     cout << n << " x 8 + " << (b + 1) << " = " << (n * 8 + (b + 1)) << endl;

     // Sin if/while/for: el operador ternario corta la recursión.
     // Mientras b < 8 se llama de nuevo con el nuevo n (gana un dígito) y b+1.
     // Nuevo n = n*10 + (b+2)   (tu a×10 = c, c+2 = d)
     (b < 8) ? fila(n * 10 + (b + 2), b + 1) : (void)0;
}
