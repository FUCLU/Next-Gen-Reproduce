#include <stdio.h>
#include <string.h>
#include <stdlib.h>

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
void bubble_sort(int *arr, int size) {
    int *end = arr + size - 1;
    while (end > arr) {
        int *p = arr;
        while (p < end) {
            if (*p > *(p + 1)) {
                int temp = *p;
                *p = *(p + 1);
                *(p + 1) = temp;
            }
            p++;
        }
        end--;
    }
}

// Tim so lon nhat trong mang
int find_max(int *arr, int size) {
    int max = *arr;
    int *p = arr + 1;
    int *end = arr + size;
    while (p < end) {
        if (*p > max) max = *p;
        p++;
    }
    return max;
}

// Dao nguoc chuoi
void reverse_string(char *str) {
    char *start = str;
    char *end = str;
    while (*end) end++;
    if (end == start) return;
    end--;
    while (start < end) {
        char temp = *start;
        *start = *end;
        *end = temp;
        start++;
        end--;
    }
}

// Tinh giai thua
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    int *numbers = (int *)malloc(6 * sizeof(int));
    int *arr = (int *)malloc(7 * sizeof(int));
    char *str = (char *)malloc(12 * sizeof(char));
    int *p;
    int *numbers_end;
    int *arr_end;
    int size = 7;
    const char *src;
    char *dst;

    if (!numbers || !arr || !str) {
        free(numbers);
        free(arr);
        free(str);
        return 1;
    }

    // Initialize numbers using pointer walking
    p = numbers;
    *p++ = 2;
    *p++ = 7;
    *p++ = 10;
    *p++ = 13;
    *p++ = 15;
    *p++ = 17;

    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    // Test prime check
    printf("Prime numbers: ");
    p = numbers;
    numbers_end = numbers + 6;
    while (p < numbers_end) {
        if (is_prime(*p)) {
            printf("%d ", *p);
        }
        p++;
    }
    printf("\n");

    // Initialize arr
    p = arr;
    *p++ = 64;
    *p++ = 25;
    *p++ = 12;
    *p++ = 22;
    *p++ = 11;
    *p++ = 90;
    *p++ = 5;

    // Test sorting
    bubble_sort(arr, size);
    printf("Sorted array: ");
    p = arr;
    arr_end = arr + size;
    while (p < arr_end) {
        printf("%d ", *p);
        p++;
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", find_max(arr, size));

    // Test string reverse
    src = "Hello World";
    dst = str;
    while ((*dst++ = *src++)) {
        // copy including null terminator
    }
    reverse_string(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial(6));

    free(numbers);
    free(arr);
    free(str);
    return 0;
}