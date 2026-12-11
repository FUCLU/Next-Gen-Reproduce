#include <stdio.h>
#include <string.h>
#include <math.h>

// Tinh Fibonacci bang mang stack (VLA)
int fibonacci(int n) {
    if (n <= 1) return n;
    int fib[n + 1];
    fib[0] = 0;
    fib[1] = 1;
    for (int i = 2; i <= n; i++) {
        fib[i] = fib[i - 1] + fib[i - 2];
    }
    return fib[n];
}

// Kiem tra so nguyen to bang duyet nguoc
int is_prime(int n) {
    if (n < 2) return 0;
    int limit = (int)sqrt((double)n);
    for (int i = limit; i >= 2; i--) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sap xep bubble sort voi vong lap trong duyet nguoc
void bubble_sort(int arr[], int size) {
    for (int i = 0; i < size - 1; i++) {
        for (int j = size - 1; j > i; j--) {
            if (arr[j] < arr[j - 1]) {
                int temp = arr[j];
                arr[j] = arr[j - 1];
                arr[j - 1] = temp;
            }
        }
    }
}

// Tim so lon nhat trong mang bang duyet nguoc
int find_max(int arr[], int size) {
    int max = arr[size - 1];
    for (int i = size - 2; i >= 0; i--) {
        if (arr[i] > max) max = arr[i];
    }
    return max;
}

// Dao nguoc chuoi bang duyet nguoc
void reverse_string(char *str) {
    int len = strlen(str);
    for (int i = len / 2 - 1; i >= 0; i--) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

// Tinh giai thua bang duyet nguoc
long factorial(int n) {
    long result = 1;
    for (int i = n; i >= 2; i--) {
        result *= i;
    }
    return result;
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    // Test prime check
    int numbers[] = {2, 7, 10, 13, 15, 17};
    int primes[6];
    int prime_count = 0;
    for (int i = 0; i < 6; i++) {
        if (is_prime(numbers[i])) {
            primes[prime_count++] = numbers[i];
        }
    }
    printf("Prime numbers: ");
    for (int i = 0; i < prime_count; i++) {
        printf("%d ", primes[i]);
    }
    printf("\n");

    // Test sorting
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", find_max(arr, size));

    // Test string reverse
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}