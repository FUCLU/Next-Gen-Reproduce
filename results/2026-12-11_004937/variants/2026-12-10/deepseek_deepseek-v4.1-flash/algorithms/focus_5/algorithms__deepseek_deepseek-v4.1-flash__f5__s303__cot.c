#include <stdio.h>
#include <string.h>

int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

int is_prime(int n) {
    if (n < 2) return 0;
    int divisor = 2;
    while (divisor * divisor <= n) {
        if (n % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

void bubble_sort(int *arr, int size) {
    int *end = arr + size;
    int *outer = arr;
    while (outer < end - 1) {
        int *inner = arr;
        int *inner_end = end - 1 - (outer - arr);
        while (inner < inner_end) {
            if (*inner > *(inner + 1)) {
                int temp = *inner;
                *inner = *(inner + 1);
                *(inner + 1) = temp;
            }
            inner++;
        }
        outer++;
    }
}

int find_max(int *arr, int size) {
    int max = *arr;
    int *ptr = arr + 1;
    int *end = arr + size;
    while (ptr < end) {
        if (*ptr > max) max = *ptr;
        ptr++;
    }
    return max;
}

void reverse_string(char *str) {
    size_t len = strlen(str);
    char *left = str;
    char *right = str + len - 1;
    while (left < right) {
        char temp = *left;
        *left = *right;
        *right = temp;
        left++;
        right--;
    }
}

long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int *num_ptr = numbers;
    int *num_end = numbers + 6;
    while (num_ptr < num_end) {
        if (is_prime(*num_ptr)) {
            printf("%d ", *num_ptr);
        }
        num_ptr++;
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
        arr_ptr++;
    }
    printf("\n");

    printf("Max value: %d\n", find_max(arr, size));

    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}