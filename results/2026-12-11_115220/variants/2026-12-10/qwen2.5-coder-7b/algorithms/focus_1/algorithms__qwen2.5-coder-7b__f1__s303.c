#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
long fib(long n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

// Kiem tra so nguyen to
int isPrime(long n) {
    if (n < 2) return 0;
    long i = 2;
    while (i * i <= n) {
        if (n % i == 0) return 0;
        i++;
    }
    return 1;
}

// Sap xep bubble sort
void bubbleSort(long arr[], long size) {
    long i = 0;
    while (i < size - 1) {
        long j = 0;
        while (j < size - i - 1) {
            if (arr[j] > arr[j + 1]) {
                long temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
            j++;
        }
        i++;
    }
}

// Tim so lon nhat trong mang
long findMax(long arr[], long size) {
    long max = arr[0];
    long i = 1;
    while (i < size) {
        if (arr[i] > max) max = arr[i];
        i++;
    }
    return max;
}

// Dao nguoc chuoi
void reverseString(char *str) {
    long len = strlen(str);
    long i = 0;
    while (i < len / 2) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
        i++;
    }
}

// Tinh giai thua
long fact(long n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %ld\n", fib(10));

    // Test prime check
    long numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long i = 0;
    while (i < 6) {
        if (isPrime(numbers[i])) {
            printf("%ld ", numbers[i]);
        }
        i++;
    }
    printf("\n");

    // Test sorting
    long arr[] = {64, 25, 12, 22, 11, 90, 5};
    long size = 7;
    bubbleSort(arr, size);
    printf("Sorted array: ");
    i = 0;
    while (i < size) {
        printf("%ld ", arr[i]);
        i++;
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", findMax(arr, size));

    // Test string reverse
    char str[] = "Hello World";
    reverseString(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}