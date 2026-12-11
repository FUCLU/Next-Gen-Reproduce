#include <stdio.h>
#include <string.h>

static inline void swap_ints(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

static inline void swap_chars(char *a, char *b) {
    char t = *a;
    *a = *b;
    *b = t;
}

static inline int is_divisible(int n, int d) {
    return n % d == 0;
}

// Tinh Fibonacci bang de quy
int fibonacci(int n) {
    switch (n <= 1) {
        case 1:
            return n;
        default:
            return fibonacci(n - 1) + fibonacci(n - 2);
    }
}

// Kiem tra so nguyen to
int is_prime(int n) {
    switch (n < 2) {
        case 1:
            return 0;
        default:
            break;
    }
    int i = 2;
    while (i * i <= n) {
        switch (is_divisible(n, i)) {
            case 1:
                return 0;
            default:
                break;
        }
        i++;
    }
    return 1;
}

// Sap xep bubble sort
void bubble_sort(int arr[], int size) {
    int i = 0;
    while (i < size - 1) {
        int j = 0;
        while (j < size - i - 1) {
            switch (arr[j] > arr[j + 1]) {
                case 1:
                    swap_ints(&arr[j], &arr[j + 1]);
                    break;
                default:
                    break;
            }
            j++;
        }
        i++;
    }
}

// Tim so lon nhat trong mang
int find_max(int arr[], int size) {
    int max = arr[0];
    int i = 1;
    while (i < size) {
        switch (arr[i] > max) {
            case 1:
                max = arr[i];
                break;
            default:
                break;
        }
        i++;
    }
    return max;
}

// Dao nguoc chuoi
void reverse_string(char *str) {
    int len = strlen(str);
    int i = 0;
    while (i < len / 2) {
        swap_chars(&str[i], &str[len - 1 - i]);
        i++;
    }
}

// Tinh giai thua
long factorial(int n) {
    switch (n <= 1) {
        case 1:
            return 1;
        default:
            return n * factorial(n - 1);
    }
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    // Test prime check
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int i = 0;
    while (i < 6) {
        switch (is_prime(numbers[i])) {
            case 1:
                printf("%d ", numbers[i]);
                break;
            default:
                break;
        }
        i++;
    }
    printf("\n");

    // Test sorting
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    i = 0;
    while (i < size) {
        printf("%d ", arr[i]);
        i++;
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