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



// union de 2 array
std::vector<int> merge(const std::vector<int>& left, const std::vector<int>& right) {
    std::vector<int> result;
    result.reserve(left.size() + right.size());
    int i = 0, j = 0;

    while (i < left.size() && j < right.size()) {
        if (left[i] <= right[j]) result.push_back(left[i++]);
        else                     result.push_back(right[j++]);
    }
    // lo que sobra de cualquiera de los dos ya está ordenado
    while (i < left.size())  result.push_back(left[i++]);
    while (j < right.size()) result.push_back(right[j++]);

    return result;
}


// for desornate array
// O(n log n) — Linearithmic time
std::vector<int> mergeSort(std::vector<int> arr) {
    if (arr.size() <= 1) return arr;
    int mid = arr.size() / 2;
    std::vector<int> left(arr.begin(), arr.begin() + mid);
    std::vector<int> right(arr.begin() + mid, arr.end());
    left = mergeSort(left);
    right = mergeSort(right);
    return merge(left, right);
}



