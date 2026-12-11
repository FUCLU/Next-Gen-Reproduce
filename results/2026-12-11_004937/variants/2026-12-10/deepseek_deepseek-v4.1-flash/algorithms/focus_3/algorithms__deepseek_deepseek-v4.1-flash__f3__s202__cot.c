#include <stdio.h>
#include <string.h>

/* Tinh Fibonacci bang de quy */
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Kiem tra so nguyen to bang de quy co gioi han */
static int is_prime_recursive(int n, int divisor) {
    if (n < 2) return 0;
    if (divisor * divisor > n) return 1;
    if (n % divisor == 0) return 0;
    return is_prime_recursive(n, divisor + 1);
}

int is_prime(int n) {
    return is_prime_recursive(n, 2);
}

/* Sap xep bubble sort bang de quy */
static void bubble_sort_pass(int arr[], int size, int index) {
    if (index >= size - 1) return;
    if (arr[index] > arr[index + 1]) {
        int temp = arr[index];
        arr[index] = arr[index + 1];
        arr[index + 1] = temp;
    }
    bubble_sort_pass(arr, size, index + 1);
}

static void bubble_sort_recursive(int arr[], int size) {
    if (size <= 1) return;
    bubble_sort_pass(arr, size, 0);
    bubble_sort_recursive(arr, size - 1);
}

void bubble_sort(int arr[], int size) {
    bubble_sort_recursive(arr, size);
}

/* Tim so lon nhat trong mang bang de quy */
static int find_max_recursive(int arr[], int size, int index, int current_max) {
    if (index >= size) return current_max;
    if (arr[index] > current_max) current_max = arr[index];
    return find_max_recursive(arr, size, index + 1, current_max);
}

int find_max(int arr[], int size) {
    if (size <= 0) return 0;
    return find_max_recursive(arr, size, 1, arr[0]);
}

/* Dao nguoc chuoi bang de quy */
static void reverse_string_recursive(char *str, int left, int right) {
    if (left >= right) return;
    char temp = str[left];
    str[left] = str[right];
    str[right] = temp;
    reverse_string_recursive(str, left + 1, right - 1);
}

void reverse_string(char *str) {
    int len = (int)strlen(str);
    if (len > 1) {
        reverse_string_recursive(str, 0, len - 1);
    }
}

/* Tinh giai thua bang de quy */
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

/* Cac ham tach biet cho tung phan cua main */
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

static void print_sorted_array_and_max(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = (int)(sizeof(arr) / sizeof(arr[0]));
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", arr[i]);
    }
    printf("\n");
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
    print_sorted_array_and_max();
    print_reversed_string();
    print_factorial_result();
    return 0;
}