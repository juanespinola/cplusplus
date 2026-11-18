#include <vector>
// Big O Notation

// O(1) - Constante
// Mismo Tiempo sin importar el tamanho de entrada

std::vector<int> numeros = {42, 7, 19, 88, 3, 56, 23, 71, 15, 64, 9, 37, 91, 28, 50};

// si no tiene & es una copia, funcion por valor
// si tiene & es el original, por ref
// const & usa el original, sin copiarlo, pero no te deja 
// modificarlo. Es lo que se usa cuando la función solo lee, por ejemplo para buscar o imprimir.
// array no modificable por const &, solo para lectura 
int getFirst(const std::vector<int>& arr)
{
    return arr[0];
}
// array modificable
int getFirst(std::vector<int>& arr)
{
    return arr[0];
}
int getItem(std::vector<int>& arr, int n)
{
    return arr[n];
}

