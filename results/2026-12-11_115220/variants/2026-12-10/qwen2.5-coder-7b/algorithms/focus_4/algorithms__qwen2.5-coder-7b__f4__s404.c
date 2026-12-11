#include <stdio.h>
#include <string.h>

// Inline function to calculate Fibonacci
static inline int fib(int n) {
    switch (n) {
        case 0:
        case 1:
            return n;
        default:
            return fib(n - 1) + fib(n - 2);
    }
}

// Inline function to check if a number is prime
static inline int prime(int n) {
    switch (n) {
        case 0:
        case 1:
            return 0;
        default:
            for (int i = 2; i * i <= n; i++) {
                if (n % i == 0) return 0;
            }
            return 1;
    }
}

// Inline function to perform bubble sort
static inline void sort(int arr[], int size) {
    for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < size - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

// Inline function to find the maximum element in an array
static inline int max(int arr[], int size) {
    int max_val = arr[0];
    for (int i = 1; i < size; i++) {
        if (arr[i] > max_val) max_val = arr[i];
    }
    return max_val;
}

// Inline function to reverse a string
static inline void reverse(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

// Inline function to calculate factorial
static inline long fact(int n) {
    switch (n) {
        case 0:
        case 1:
            return 1;
        default:
            return n * fact(n - 1);
    }
}

int main() {
    // Test Fibonacci
    printf("Fibonacci(10) = %d\n", fib(10));

    // Test prime check
    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (prime(nums[i])) {
            printf("%d ", nums[i]);
        }
    }
    printf("\n");

    // Test sorting
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", max(arr, size));

    // Test string reverse
    char str[] = "Hello World";
    reverse(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}