#include <unordered_map>

// si n <= 1 retorna n, sino hace (n - 1) + (n - 2)
int Fibonacci(int n) 
{
    if(n <= 1) return n;
    return Fibonacci(n - 1) + Fibonacci(n - 2);
}

// ahora con memoria
int Fibonacci(int n, std::unordered_map<int, int>& memo) 
{
    if(memo.count(n)) return memo[n];
    if(n <= 1) return n;
    
    memo[n] = Fibonacci(n - 1, memo) + Fibonacci(n - 2, memo);
    return memo[n];
}