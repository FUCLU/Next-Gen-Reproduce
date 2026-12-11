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
    int i = 0;
    while (i < size - 1) {
        int j = 0;
        while (j < size - i - 1) {
            if (*(arr + j) > *(arr + j + 1)) {
                int temp = *(arr + j);
                *(arr + j) = *(arr + j + 1);
                *(arr + j + 1) = temp;
            }
            j++;
        }
        i++;
    }
}

// Tim so lon nhat trong mang
int find_max(int arr[], int size) {
    int max = *arr;
    int i = 1;
    while (i < size) {
        if (*(arr + i) > max) max = *(arr + i);
        i++;
    }
    return max;
}

// Dao nguoc chuoi
void reverse_string(char *str) {
    int len = strlen(str);
    int i = 0;
    while (i < len / 2) {
        char temp = *(str + i);
        *(str + i) = *(str + len - 1 - i);
        *(str + len - 1 - i) = temp;
        i++;
    }
}

// Tinh giai thua
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    // Test prime check
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int i = 0;
    while (i < 6) {
        if (is_prime(*(numbers + i))) {
            printf("%d ", *(numbers + i));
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
        printf("%d ", *(arr + i));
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