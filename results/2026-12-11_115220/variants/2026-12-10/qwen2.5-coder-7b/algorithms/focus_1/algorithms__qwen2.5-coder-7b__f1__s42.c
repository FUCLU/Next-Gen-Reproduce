#include <stdio.h>
#include <string.h>

// Calculate Fibonacci using iteration
long calculateFibonacci(long n) {
    if (n <= 1) return n;
    long first = 0, second = 1, next;
    for (long i = 2; i <= n; i++) {
        next = first + second;
        first = second;
        second = next;
    }
    return next;
}

// Check if a number is prime
int checkPrime(long n) {
    if (n < 2) return 0;
    long i = 2;
    while (i * i <= n) {
        if (n % i == 0) return 0;
        i++;
    }
    return 1;
}

// Sort array using bubble sort
void sortArray(long arr[], long size) {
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

// Find the maximum value in an array
long findMaximum(long arr[], long size) {
    long max = arr[0];
    long i = 1;
    while (i < size) {
        if (arr[i] > max) max = arr[i];
        i++;
    }
    return max;
}

// Reverse a string
void reverseStr(char *str) {
    long len = strlen(str);
    long i = 0;
    while (i < len / 2) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
        i++;
    }
}

// Calculate factorial using iteration
long calculateFactorial(long n) {
    if (n <= 1) return 1;
    long result = 1;
    for (long i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %ld\n", calculateFibonacci(10));

    // Test prime check
    long numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long i = 0;
    while (i < 6) {
        if (checkPrime(numbers[i])) {
            printf("%ld ", numbers[i]);
        }
        i++;
    }
    printf("\n");

    // Test sorting
    long arr[] = {64, 25, 12, 22, 11, 90, 5};
    long size = 7;
    sortArray(arr, size);
    printf("Sorted array: ");
    i = 0;
    while (i < size) {
        printf("%ld ", arr[i]);
        i++;
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", findMaximum(arr, size));

    // Test string reverse
    char str[] = "Hello World";
    reverseStr(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", calculateFactorial(6));

    return 0;
}