#include <stdio.h>
#include <string.h>

/* Fibonacci: bounded recursion with explicit base case. */
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Prime check: recursive divisor scan with explicit base cases. */
static int is_prime_rec(int n, int divisor) {
    if (n < 2) return 0;
    if (divisor > n / divisor) return 1;
    if (n % divisor == 0) return 0;
    return is_prime_rec(n, divisor + 1);
}

int is_prime(int n) {
    return is_prime_rec(n, 2);
}

/* Bubble sort: recursive passes and recursive adjacent comparisons. */
static void swap_ints(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

static void bubble_sort_pass(int arr[], int size, int j) {
    if (j >= size - 1) return;
    if (arr[j] > arr[j + 1]) {
        swap_ints(&arr[j], &arr[j + 1]);
    }
    bubble_sort_pass(arr, size, j + 1);
}

void bubble_sort(int arr[], int size) {
    if (size <= 1) return;
    bubble_sort_pass(arr, size, 0);
    bubble_sort(arr, size - 1);
}

/* Max: recursive scan with explicit base case. */
static int find_max_rec(int arr[], int size, int index, int current_max) {
    if (index >= size) return current_max;
    if (arr[index] > current_max) current_max = arr[index];
    return find_max_rec(arr, size, index + 1, current_max);
}

int find_max(int arr[], int size) {
    return find_max_rec(arr, size, 1, arr[0]);
}

/* String reverse: recursive two-pointer swap with explicit base case. */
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

/* Factorial: bounded recursion with explicit base case. */
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

/* Helper: recursive integer array printing preserves exact spacing. */
static void print_int_array_rec(const int arr[], int size, int index) {
    if (index >= size) return;
    printf("%d ", arr[index]);
    print_int_array_rec(arr, size, index + 1);
}

/* Helper: recursive prime printing preserves exact spacing. */
static void print_primes_rec(const int numbers[], int size, int index) {
    if (index >= size) return;
    if (is_prime(numbers[index])) {
        printf("%d ", numbers[index]);
    }
    print_primes_rec(numbers, size, index + 1);
}

/* Decomposed test drivers. */
static void test_fibonacci(void) {
    printf("Fibonacci(10) = %d\n", fibonacci(10));
}

static void test_prime_numbers(void) {
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    print_primes_rec(numbers, 6, 0);
    printf("\n");
}

static void test_sorting(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    print_int_array_rec(arr, size, 0);
    printf("\n");
}

static void test_max(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Max value: %d\n", find_max(arr, size));
}

static void test_reverse_string(void) {
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);
}

static void test_factorial(void) {
    printf("Factorial(6) = %ld\n", factorial(6));
}

int main() {
    test_fibonacci();
    test_prime_numbers();
    test_sorting();
    test_max();
    test_reverse_string();
    test_factorial();
    return 0;
}