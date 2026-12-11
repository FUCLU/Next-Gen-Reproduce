#include <stdio.h>
#include <string.h>

int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int is_prime(int n) {
    if (n < 2) return 0;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

void bubble_sort(int *arr, int size) {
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

int find_max(int *arr, int size) {
    int max = *arr;
    for (int i = 1; i < size; i++) {
        if (*(arr + i) > max) max = *(arr + i);
    }
    return max;
}

void reverse_string(char *str) {
    int len = (int)strlen(str);
    if (len > 1) {
        char *left = str;
        char *right = str + len - 1;
        while (left < right) {
            char temp = *left;
            *left = *right;
            *right = temp;
            ++left;
            --right;
        }
    }
}

long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    int numbers[] = {2, 7, 10, 13, 15, 17};
    int *num_ptr = numbers;
    int *num_end = numbers + 6;
    printf("Prime numbers: ");
    while (num_ptr < num_end) {
        if (is_prime(*num_ptr)) {
            printf("%d ", *num_ptr);
        }
        ++num_ptr;
    }
    printf("\n");

    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    int *arr_ptr = arr;
    int *arr_end = arr + size;
    while (arr_ptr < arr_end) {
        printf("%d ", *arr_ptr);
        ++arr_ptr;
    }
    printf("\n");

    printf("Max value: %d\n", find_max(arr, size));

    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}