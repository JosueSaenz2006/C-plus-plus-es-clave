

#include "Utilidades.hpp"

Utilidades::Utilidades(){

}

void Utilidades::serieFibonacci(int total){
     int a = 0;
     int b = 1;
     int c = -1;

     cout << a << " , " <<  b;

     for(int i=0;i<total;i++){
          c = a+b;
          a = b; 
          b = c;
          cout << " , " << c;
     }
     cout << endl;
}