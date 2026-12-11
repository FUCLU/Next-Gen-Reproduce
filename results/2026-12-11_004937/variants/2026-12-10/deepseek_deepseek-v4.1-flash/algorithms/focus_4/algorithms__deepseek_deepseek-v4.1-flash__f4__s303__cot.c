#include <stdio.h>
#include <string.h>

/* Static inline helper: swap two integers */
static inline void swap_ints(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

/* Static inline helper: print an integer array with trailing spaces */
static inline void print_int_array(const int arr[], int size) {
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
}

/* Fibonacci using switch on the base-case condition */
int fibonacci(int n) {
    switch (n <= 1) {
        case 1:
            return n;
        default:
            return fibonacci(n - 1) + fibonacci(n - 2);
    }
}

/* Prime check using switch on the early-exit condition */
int is_prime(int n) {
    switch (n < 2) {
        case 1:
            return 0;
        default:
            break;
    }
    for (int i = 2; i * i <= n; i++) {
        switch (n % i == 0) {
            case 1:
                return 0;
            default:
                break;
        }
    }
    return 1;
}

/* Static inline helper: print prime numbers from an array */
static inline void print_prime_numbers(const int arr[], int size) {
    for (int i = 0; i < size; i++) {
        switch (is_prime(arr[i])) {
            case 1:
                printf("%d ", arr[i]);
                break;
            default:
                break;
        }
    }
}

/* Bubble sort using switch and swap_ints helper */
void bubble_sort(int arr[], int size) {
    for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < size - i - 1; j++) {
            switch (arr[j] > arr[j + 1]) {
                case 1:
                    swap_ints(&arr[j], &arr[j + 1]);
                    break;
                default:
                    break;
            }
        }
    }
}

/* Find maximum using switch */
int find_max(int arr[], int size) {
    int max = arr[0];
    for (int i = 1; i < size; i++) {
        switch (arr[i] > max) {
            case 1:
                max = arr[i];
                break;
            default:
                break;
        }
    }
    return max;
}

/* Reverse string using while loop instead of for */
void reverse_string(char *str) {
    int len = strlen(str);
    int i = 0;
    while (i < len / 2) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
        i++;
    }
}

/* Factorial using switch on the base-case condition */
long factorial(int n) {
    switch (n <= 1) {
        case 1:
            return 1;
        default:
            return n * factorial(n - 1);
    }
}

int main() {
    /* Reorder independent computations before printing */
    int fib10 = fibonacci(10);

    int numbers[] = {2, 7, 10, 13, 15, 17};
    int numbers_size = 6;

    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    int max_val = find_max(arr, size);

    char str[] = "Hello World";
    reverse_string(str);

    long fact6 = factorial(6);

    /* Print in the exact original order and format */
    printf("Fibonacci(10) = %d\n", fib10);

    printf("Prime numbers: ");
    print_prime_numbers(numbers, numbers_size);
    printf("\n");

    printf("Sorted array: ");
    print_int_array(arr, size);
    printf("\n");

    printf("Max value: %d\n", max_val);

    printf("Reversed: %s\n", str);

    printf("Factorial(6) = %ld\n", fact6);

    return 0;
}