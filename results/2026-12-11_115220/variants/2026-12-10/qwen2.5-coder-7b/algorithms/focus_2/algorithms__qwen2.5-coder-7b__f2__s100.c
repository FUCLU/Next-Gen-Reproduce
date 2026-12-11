#include <stdio.h>
#include <string.h>

// Calculate Fibonacci using iteration
int calculateFibonacci(int n) {
    if (n <= 1) return n;
    int a = 0, b = 1, c;
    for (int i = 2; i <= n; i++) {
        c = a + b;
        a = b;
        b = c;
    }
    return b;
}

// Check if a number is prime
int checkPrime(int n) {
    if (n < 2) return 0;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sort array using bubble sort
void sortArray(int arr[], int size) {
    for (int i = size - 1; i > 0; i--) {
        for (int j = 0; j < i; j++) {
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

// Find the maximum value in an array
int getMaxValue(int arr[], int size) {
    int max = arr[size - 1];
    for (int i = size - 2; i >= 0; i--) {
        if (arr[i] > max) max = arr[i];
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

// Calculate factorial using iteration
long calculateFactorial(int n) {
    if (n <= 1) return 1;
    long result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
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
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    sortArray(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", getMaxValue(arr, size));

    // Test string reverse
    char str[] = "Hello World";
    reverseString(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", calculateFactorial(6));

    return 0;
}