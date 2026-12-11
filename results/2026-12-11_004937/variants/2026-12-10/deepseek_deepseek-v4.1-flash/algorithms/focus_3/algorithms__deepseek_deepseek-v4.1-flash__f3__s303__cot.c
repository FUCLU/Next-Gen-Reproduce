#include <stdio.h>
#include <string.h>

/* Recursive Fibonacci with explicit base cases. */
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Recursive primality test helper. */
static int is_prime_rec(int n, int divisor) {
    if (n < 2) return 0;
    if (divisor * divisor > n) return 1;
    if (n % divisor == 0) return 0;
    return is_prime_rec(n, divisor + 1);
}

int is_prime(int n) {
    return is_prime_rec(n, 2);
}

/* Swap helper for sorting. */
static void swap_ints(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

/* Recursive bubble sort: one pass moves largest to end, then sort prefix. */
void bubble_sort(int arr[], int size) {
    if (size <= 1) return;
    for (int i = 0; i < size - 1; i++) {
        if (arr[i] > arr[i + 1]) {
            swap_ints(&arr[i], &arr[i + 1]);
        }
    }
    bubble_sort(arr, size - 1);
}

/* Recursive maximum finder. */
int find_max(int arr[], int size) {
    if (size <= 0) return 0;
    if (size == 1) return arr[0];
    int max_rest = find_max(arr, size - 1);
    return (arr[size - 1] > max_rest) ? arr[size - 1] : max_rest;
}

/* Recursive string reversal helper. */
static void reverse_string_rec(char *str, int left, int right) {
    if (left >= right) return;
    char temp = str[left];
    str[left] = str[right];
    str[right] = temp;
    reverse_string_rec(str, left + 1, right - 1);
}

void reverse_string(char *str) {
    int len = (int)strlen(str);
    reverse_string_rec(str, 0, len - 1);
}

/* Recursive factorial with explicit base case. */
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

/* Cohesive output helpers. */
static void print_fibonacci_result(void) {
    printf("Fibonacci(10) = %d\n", fibonacci(10));
}

static void print_prime_numbers(void) {
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (is_prime(numbers[i])) {
            printf("%d ", numbers[i]);
        }
    }
    printf("\n");
}

static void print_sorted_array(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");
}

static void print_max_value(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Max value: %d\n", find_max(arr, size));
}

static void print_reversed_string(void) {
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);
}

static void print_factorial_result(void) {
    printf("Factorial(6) = %ld\n", factorial(6));
}

int main(void) {
    print_fibonacci_result();
    print_prime_numbers();
    print_sorted_array();
    print_max_value();
    print_reversed_string();
    print_factorial_result();
    return 0;
}