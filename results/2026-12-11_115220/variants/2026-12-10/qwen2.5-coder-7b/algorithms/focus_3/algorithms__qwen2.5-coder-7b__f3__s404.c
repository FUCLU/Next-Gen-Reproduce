#include <stdio.h>
#include <string.h>

// Helper function for Fibonacci
int fibHelper(int n, int a, int b) {
    if (n == 0) return a;
    return fibHelper(n - 1, b, a + b);
}

// Recursive Fibonacci function
int fibonacci(int n) {
    return fibHelper(n, 0, 1);
}

// Helper function for prime check
int primeHelper(int n, int i) {
    if (n < 2) return 0;
    if (i * i > n) return 1;
    if (n % i == 0) return 0;
    return primeHelper(n, i + 1);
}

// Recursive prime check function
int is_prime(int n) {
    return primeHelper(n, 2);
}

// Recursive bubble sort
void bubble_sortHelper(int arr[], int size, int i, int j) {
    if (i == size - 1) return;
    if (j == size - i - 1) {
        bubble_sortHelper(arr, size, i + 1, 0);
        return;
    }
    if (arr[j] > arr[j + 1]) {
        int temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
    }
    bubble_sortHelper(arr, size, i, j + 1);
}

// Recursive bubble sort function
void bubble_sort(int arr[], int size) {
    bubble_sortHelper(arr, size, 0, 0);
}

// Recursive function to find max
int find_maxHelper(int arr[], int size, int max, int i) {
    if (i == size) return max;
    if (arr[i] > max) max = arr[i];
    return find_maxHelper(arr, size, max, i + 1);
}

// Recursive max function
int find_max(int arr[], int size) {
    return find_maxHelper(arr, size, arr[0], 1);
}

// Recursive function to reverse string
void reverse_stringHelper(char *str, int start, int end) {
    if (start >= end) return;
    char temp = str[start];
    str[start] = str[end];
    str[end] = temp;
    reverse_stringHelper(str, start + 1, end - 1);
}

// Recursive string reverse function
void reverse_string(char *str) {
    int len = strlen(str);
    reverse_stringHelper(str, 0, len - 1);
}

// Recursive factorial function
long factorialHelper(int n, long result) {
    if (n <= 1) return result;
    return factorialHelper(n - 1, result * n);
}

// Recursive factorial function
long factorial(int n) {
    return factorialHelper(n, 1);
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