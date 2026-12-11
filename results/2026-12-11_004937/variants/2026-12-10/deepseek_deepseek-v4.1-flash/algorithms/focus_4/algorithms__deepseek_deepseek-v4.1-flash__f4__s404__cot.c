#include <stdio.h>
#include <string.h>

static inline void swap_int(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

static inline void swap_char(char *a, char *b) {
    char temp = *a;
    *a = *b;
    *b = temp;
}

static inline int int_greater(int a, int b) {
    return a > b;
}

static inline int max_int(int a, int b) {
    return (a > b) ? a : b;
}

int fibonacci(int n) {
    switch (n <= 1) {
        case 1:
            return n;
        default:
            return fibonacci(n - 1) + fibonacci(n - 2);
    }
}

int is_prime(int n) {
    switch (n < 2) {
        case 1:
            return 0;
        default:
            break;
    }

    for (int i = 2; i * i <= n; i++) {
        switch (n % i) {
            case 0:
                return 0;
            default:
                break;
        }
    }

    return 1;
}

void bubble_sort(int arr[], int size) {
    for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < size - i - 1; j++) {
            switch (int_greater(arr[j], arr[j + 1])) {
                case 1:
                    swap_int(&arr[j], &arr[j + 1]);
                    break;
                default:
                    break;
            }
        }
    }
}

int find_max(int arr[], int size) {
    int max = arr[0];

    for (int i = 1; i < size; i++) {
        max = max_int(max, arr[i]);
    }

    return max;
}

void reverse_string(char *str) {
    int len = (int)strlen(str);

    for (int i = 0; i < len / 2; i++) {
        swap_char(&str[i], &str[len - 1 - i]);
    }
}

long factorial(int n) {
    switch (n <= 1) {
        case 1:
            return 1;
        default:
            return n * factorial(n - 1);
    }
}

int main(void) {
    int numbers[] = {2, 7, 10, 13, 15, 17};
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    char str[] = "Hello World";

    bubble_sort(arr, size);

    printf("Fibonacci(10) = %d\n", fibonacci(10));

    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        switch (is_prime(numbers[i])) {
            case 1:
                printf("%d ", numbers[i]);
                break;
            default:
                break;
        }
    }
    printf("\n");

    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    printf("Max value: %d\n", find_max(arr, size));

    reverse_string(str);
    printf("Reversed: %s\n", str);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}