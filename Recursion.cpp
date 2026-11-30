int factorial(int n)
{
    // sabemos que factorial de 0 o 1 es siempre 1
    if(n == 1)
        return 1;

    // empieza el recursivo
    return n * factorial(n - 1);
    
}