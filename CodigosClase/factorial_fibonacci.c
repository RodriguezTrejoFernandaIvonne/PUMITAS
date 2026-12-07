int factorial(int n) {
    if (n == 1 || n == 0) {
        return 1;
    }
    return n * factorial(n - 1);
}

// Fibonacci (num)
// if (num == 0) return 0
// if (num == 1) return 1
// return Fibonacci(n-1) + Fibonacci(n-2)