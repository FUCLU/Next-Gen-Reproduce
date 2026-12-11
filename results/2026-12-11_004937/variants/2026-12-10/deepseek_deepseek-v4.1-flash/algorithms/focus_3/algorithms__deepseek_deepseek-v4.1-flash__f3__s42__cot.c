#include <stdio.h>
#include <string.h>

/* Recursive Fibonacci with explicit base case */
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Helper for primality: checks divisors from d upward */
static int is_prime_from(int n, int d) {
    if (d * d > n) return 1;
    if (n % d == 0) return 0;
    return is_prime_from(n, d + 1);
}

int is_prime(int n) {
    if (n < 2) return 0;
    return is_prime_from(n, 2);
}

/* Recursive bubble sort: one pass */
static void bubble_sort_pass(int arr[], int size, int i, int j) {
    if (j >= size - i - 1) return;
    if (arr[j] > arr[j + 1]) {
        int temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
    }
    bubble_sort_pass(arr, size, i, j + 1);
}

/* Recursive bubble sort: outer loop */
static void bubble_sort_rec(int arr[], int size, int i) {
    if (i >= size - 1) return;
    bubble_sort_pass(arr, size, i, 0);
    bubble_sort_rec(arr, size, i + 1);
}

void bubble_sort(int arr[], int size) {
    if (size > 1) {
        bubble_sort_rec(arr, size, 0);
    }
}

/* Recursive max finder */
static int find_max_from(int arr[], int size, int index, int current_max) {
    if (index >= size) return current_max;
    if (arr[index] > current_max) current_max = arr[index];
    return find_max_from(arr, size, index + 1, current_max);
}

int find_max(int arr[], int size) {
    if (size <= 0) return 0;
    return find_max_from(arr, size, 1, arr[0]);
}

/* Recursive string reversal */
static void reverse_string_range(char *str, int left, int right) {
    if (left >= right) return;
    char temp = str[left];
    str[left] = str[right];
    str[right] = temp;
    reverse_string_range(str, left + 1, right - 1);
}

void reverse_string(char *str) {
    int len = (int)strlen(str);
    if (len > 1) {
        reverse_string_range(str, 0, len - 1);
    }
}

/* Recursive factorial */
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

/* Cohesive output helpers */
static void print_fibonacci_result(void) {
    printf("Fibonacci(10) = %d\n", fibonacci(10));
}

static void print_prime_numbers(void) {
    int numbers[] = {2, 7, 10, 13, 15, 17};
    int count = (int)(sizeof(numbers) / sizeof(numbers[0]));
    printf("Prime numbers: ");
    for (int i = 0; i < count; i++) {
        if (is_prime(numbers[i])) {
            printf("%d ", numbers[i]);
        }
    }
    printf("\n");
}

static void print_sorted_array(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = (int)(sizeof(arr) / sizeof(arr[0]));
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");
}

static void print_max_value(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = (int)(sizeof(arr) / sizeof(arr[0]));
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

int main() {
    print_fibonacci_result();
    print_prime_numbers();
    print_sorted_array();
    print_max_value();
    print_reversed_string();
    print_factorial_result();
    return 0;
}