#include <stdio.h>
#include "funciones.h"

int main(void) {
    printf("Hello, world!\n");
    
    // Usar las funciones del nuevo archivo
    printf("Suma de 5 + 3 = %d\n", suma(5, 3));
    saludar("Usuario");
    
    return 0;
}