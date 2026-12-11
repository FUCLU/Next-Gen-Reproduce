#include <stdio.h>
#include <string.h>

// Calculate Fibonacci using recursion
int calculateFibonacci(int n) {
    if (n <= 1) return n;
    return calculateFibonacci(n - 1) + calculateFibonacci(n - 2);
}

// Check if a number is prime
int checkPrime(int n) {
    if (n < 2) return 0;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sort an array using bubble sort
void sortArray(int array[], int size) {
    for (int i = size - 1; i >= 0; i--) {
        for (int j = 0; j < i; j++) {
            if (array[j] > array[j + 1]) {
                int temp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = temp;
            }
        }
    }
}

// Find the maximum value in an array
int getMax(int array[], int size) {
    int max = array[size - 1];
    for (int i = size - 2; i >= 0; i--) {
        if (array[i] > max) max = array[i];
    }
    return max;
}

// Reverse a string
void reverseString(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

// Calculate factorial
long calculateFactorial(int n) {
    if (n <= 1) return 1;
    return n * calculateFactorial(n - 1);
}

int main() {
    // Test Fibonacci
    printf("Fibonacci(10) = %d\n", calculateFibonacci(10));

    // Test prime check
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (checkPrime(numbers[i])) {
            printf("%d ", numbers[i]);
        }
    }
    printf("\n");

    // Test sorting
    int array[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    sortArray(array, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", array[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", getMax(array, size));

    // Test string reverse
    char str[] = "Hello World";
    reverseString(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", calculateFactorial(6));

    return 0;
}