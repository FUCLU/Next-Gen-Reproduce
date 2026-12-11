#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

// Kiem tra so nguyen to
int is_prime(int n) {
    if (n < 2) return 0;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

// Sap xep bubble sort
void bubble_sort(int arr[], int size) {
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

// Tim so lon nhat trong mang
int find_max(int arr[], int size) {
    int max = arr[0];
    for (int i = 1; i < size; i++) {
        if (arr[i] > max) max = arr[i];
    }
    return max;
}

// Dao nguoc chuoi
void reverse_string(char *str) {
    int len = strlen(str);
    for (int i = 0; i < len / 2; i++) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

// Tinh giai thua
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

static inline void print_fibonacci() {
    printf("Fibonacci(10) = %d\n", fibonacci(10));
}

static inline void print_prime_numbers() {
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (is_prime(numbers[i])) {
            printf("%d ", numbers[i]);
        }
    }
    printf("\n");
}

static inline void print_sorted_array() {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");
}

static inline void print_max_value() {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    printf("Max value: %d\n", find_max(arr, size));
}

static inline void print_reversed_string() {
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);
}

static inline void print_factorial() {
    printf("Factorial(6) = %ld\n", factorial(6));
}

int main() {
    print_fibonacci();
    print_prime_numbers();
    print_sorted_array();
    print_max_value();
    print_reversed_string();
    print_factorial();

    return 0;
}