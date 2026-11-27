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


// O(n) — Linear time
int findMax(const std::vector<int>& arr) {
    int maximum = arr[0];
    for (int i = 1; i < (int)arr.size(); i++) {
        if (arr[i] > maximum) {
            maximum = arr[i];
        }
    }
    return maximum;
}

// O(n²) — Quadratic time
bool hasDuplicate(const std::vector<int>& arr) {
    for (int i = 0; i < (int)arr.size(); i++) {
        for (int j = i + 1; j < (int)arr.size(); j++) {
            if (arr[i] == arr[j]) {
                return true;
            }
        }
    }
    return false;
}

// for Ordenate Array
// O(log n) — Logarithmic time
int binarySearch(const std::vector<int>& arr, int target) {
    int lower = 0, higher = (int)arr.size() - 1;
    while (lower <= higher)
    {
        int middle = (lower + higher) / 2;
        if(arr[middle] == target) return middle;        // si lo que esta en arr[middle] es igual a lo que busco, retorna el indice
        if(arr[middle] < target) lower = middle + 1;    // si el valor de arr[middle] es menor lo que busco entonces lower es middle + 1
        else higher = middle - 1;
    }
    return -1;
}
