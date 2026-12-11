#include <stdio.h>
#include <string.h>

// Calculate Fibonacci using recursion
int fib(int n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

// Check if a number is prime
int prime_check(int n) {
    if (n < 2) return 0;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sort array using bubble sort
void sort_arr(int *arr, int size) {
    for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < size - i - 1; j++) {
            if (*(arr + j) > *(arr + j + 1)) {
                int temp = *(arr + j);
                *(arr + j) = *(arr + j + 1);
                *(arr + j + 1) = temp;
            }
        }
    }
}

// Find the maximum value in an array
int max_val(int *arr, int size) {
    int max = *arr;
    for (int i = 1; i < size; i++) {
        if (*(arr + i) > max) max = *(arr + i);
    }
    return max;
}

// Reverse a string using pointers
void reverse_str(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char temp = *(str + i);
        *(str + i) = *(str + len - 1 - i);
        *(str + len - 1 - i) = temp;
    }
}

// Calculate factorial using recursion
long fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int main() {
    // Test Fibonacci
    printf("Fibonacci(10) = %d\n", fib(10));

    // Test prime check
    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (prime_check(nums[i])) {
            printf("%d ", nums[i]);
        }
    }
    printf("\n");

    // Test sorting
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int sz = 7;
    sort_arr(arr, sz);
    printf("Sorted array: ");
    for (int i = 0; i < sz; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", max_val(arr, sz));

    // Test string reverse
    char str[] = "Hello World";
    reverse_str(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}