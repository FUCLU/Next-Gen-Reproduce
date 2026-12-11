#include <stdio.h>
#include <string.h>

// Calculate Fibonacci using iterative approach
long calculateFibonacci(long n) {
    if (n <= 1) return n;
    long a = 0, b = 1, c;
    for (long i = 2; i <= n; i++) {
        c = a + b;
        a = b;
        b = c;
    }
    return b;
}

// Check if a number is prime
int checkPrime(long n) {
    if (n < 2) return 0;
    for (long i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sort an array using bubble sort
void sortArray(long arr[], long size) {
    for (long i = 0; i < size - 1; i++) {
        for (long j = 0; j < size - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                long temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

// Find the maximum element in an array
long findMaximum(long arr[], long size) {
    long max = arr[0];
    for (long i = 1; i < size; i++) {
        if (arr[i] > max) max = arr[i];
    }
    return max;
}

// Reverse a string
void reverseString(char *str) {
    long len = strlen(str);
    for (long i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

// Calculate factorial using iterative approach
long calculateFactorial(long n) {
    if (n <= 1) return 1;
    long result = 1;
    for (long i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

int main() {
    // Test Fibonacci
    printf("Fibonacci(10) = %ld\n", calculateFibonacci(10));

    // Test prime check
    long testNumbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (long i = 0; i < 6; i++) {
        if (checkPrime(testNumbers[i])) {
            printf("%ld ", testNumbers[i]);
        }
    }
    printf("\n");

    // Test sorting
    long testArray[] = {64, 25, 12, 22, 11, 90, 5};
    long testSize = 7;
    sortArray(testArray, testSize);
    printf("Sorted array: ");
    for (long i = 0; i < testSize; i++) {
        printf("%ld ", testArray[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", findMaximum(testArray, testSize));

    // Test string reverse
    char testString[] = "Hello World";
    reverseString(testString);
    printf("Reversed: %s\n", testString);

    // Test factorial
    printf("Factorial(6) = %ld\n", calculateFactorial(6));

    return 0;
}