#include <stdio.h>
#include <string.h>

// Helper function for Fibonacci
int fib_helper(int n, int a, int b) {
    if (n == 0) return a;
    return fib_helper(n - 1, b, a + b);
}

// Recursive Fibonacci function
int fibonacci(int n) {
    return fib_helper(n, 0, 1);
}

// Recursive prime check
int is_prime_helper(int n, int i) {
    if (n < 2) return 0;
    if (i * i > n) return 1;
    if (n % i == 0) return 0;
    return is_prime_helper(n, i + 1);
}

int is_prime(int n) {
    return is_prime_helper(n, 2);
}

// Recursive bubble sort
void bubble_sort_helper(int arr[], int size, int i, int j) {
    if (i == size - 1) return;
    if (j == size - i - 1) {
        bubble_sort_helper(arr, size, i + 1, 0);
        return;
    }
    if (arr[j] > arr[j + 1]) {
        int temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
    }
    bubble_sort_helper(arr, size, i, j + 1);
}

void bubble_sort(int arr[], int size) {
    bubble_sort_helper(arr, size, 0, 0);
}

// Recursive max finder
int find_max_helper(int arr[], int size, int i) {
    if (i == size - 1) return arr[i];
    int max_rest = find_max_helper(arr, size, i + 1);
    return arr[i] > max_rest ? arr[i] : max_rest;
}

int find_max(int arr[], int size) {
    return find_max_helper(arr, size, 0);
}

// Recursive string reverse
void reverse_string_helper(char *str, int start, int end) {
    if (start >= end) return;
    char temp = str[start];
    str[start] = str[end];
    str[end] = temp;
    reverse_string_helper(str, start + 1, end - 1);
}

void reverse_string(char *str) {
    int len = strlen(str);
    reverse_string_helper(str, 0, len - 1);
}

// Recursive factorial
long factorial_helper(int n) {
    if (n <= 1) return 1;
    return n * factorial_helper(n - 1);
}

long factorial(int n) {
    return factorial_helper(n);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fibonacci(10));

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