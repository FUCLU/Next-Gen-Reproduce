#include <stdio.h>
#include <string.h>

// Recursive Fibonacci function
int fib_recursive(int n) {
    if (n <= 1) return n;
    return fib_recursive(n - 1) + fib_recursive(n - 2);
}

// Helper function to check if a number is prime
int is_prime_helper(int n, int i) {
    if (n < 2) return 0;
    if (i * i > n) return 1;
    if (n % i == 0) return 0;
    return is_prime_helper(n, i + 1);
}

// Recursive prime check function
int is_prime(int n) {
    return is_prime_helper(n, 2);
}

// Recursive bubble sort function
void bubble_sort_recursive(int arr[], int size, int i, int j) {
    if (i == size - 1) return;
    if (j == size - i - 1) {
        bubble_sort_recursive(arr, size, i + 1, 0);
    } else {
        if (arr[j] > arr[j + 1]) {
            int temp = arr[j];
            arr[j] = arr[j + 1];
            arr[j + 1] = temp;
        }
        bubble_sort_recursive(arr, size, i, j + 1);
    }
}

// Recursive function to find the maximum value in an array
int find_max_recursive(int arr[], int size, int max) {
    if (size == 0) return max;
    if (arr[size - 1] > max) max = arr[size - 1];
    return find_max_recursive(arr, size - 1, max);
}

// Recursive function to reverse a string
void reverse_string_recursive(char *str, int start, int end) {
    if (start >= end) return;
    char temp = str[start];
    str[start] = str[end];
    str[end] = temp;
    reverse_string_recursive(str, start + 1, end - 1);
}

// Recursive factorial function
long factorial_recursive(int n) {
    if (n <= 1) return 1;
    return n * factorial_recursive(n - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fib_recursive(10));

    // Test prime check
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (is_prime(numbers[i])) {
            printf("%d ", numbers[i]);
        }
    }
    printf("\n");

    // Test sorting
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort_recursive(arr, size, 0, 0);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", find_max_recursive(arr, size, arr[0]));

    // Test string reverse
    char str[] = "Hello World";
    reverse_string_recursive(str, 0, strlen(str) - 1);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial_recursive(6));

    return 0;
}