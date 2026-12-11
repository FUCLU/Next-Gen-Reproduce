#include <stdio.h>
#include <string.h>

/* Helper: swap two integers */
static void swap_int(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

/* Recursive pass of bubble sort: moves largest to end of current subarray */
static void bubble_sort_pass(int arr[], int size) {
    if (size <= 1) return;
    if (arr[0] > arr[1]) {
        swap_int(&arr[0], &arr[1]);
    }
    bubble_sort_pass(arr + 1, size - 1);
}

/* Bubble sort via bounded recursion */
void bubble_sort(int arr[], int size) {
    if (size <= 1) return;
    bubble_sort_pass(arr, size);
    bubble_sort(arr, size - 1);
}

/* Recursive prime check: test divisors from i up to sqrt(n) */
static int is_prime_rec(int n, int i) {
    if (i * i > n) return 1;
    if (n % i == 0) return 0;
    return is_prime_rec(n, i + 1);
}

int is_prime(int n) {
    if (n < 2) return 0;
    return is_prime_rec(n, 2);
}

/* Recursive maximum finder */
static int find_max_rec(const int arr[], int size, int index, int current_max) {
    if (index >= size) return current_max;
    if (arr[index] > current_max) {
        current_max = arr[index];
    }
    return find_max_rec(arr, size, index + 1, current_max);
}

int find_max(int arr[], int size) {
    return find_max_rec(arr, size, 1, arr[0]);
}

/* Recursive string reversal */
static void reverse_string_rec(char *str, int left, int right) {
    if (left >= right) return;
    char temp = str[left];
    str[left] = str[right];
    str[right] = temp;
    reverse_string_rec(str, left + 1, right - 1);
}

void reverse_string(char *str) {
    int len = (int)strlen(str);
    if (len > 1) {
        reverse_string_rec(str, 0, len - 1);
    }
}

/* Fibonacci (already recursive, kept signature) */
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Factorial (already recursive, kept signature) */
long factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

/* Recursive printing helpers for main decomposition */
static void print_primes_rec(const int numbers[], int size, int index) {
    if (index >= size) return;
    if (is_prime(numbers[index])) {
        printf("%d ", numbers[index]);
    }
    print_primes_rec(numbers, size, index + 1);
}

static void print_array_rec(const int arr[], int size, int index) {
    if (index >= size) return;
    printf("%d ", arr[index]);
    print_array_rec(arr, size, index + 1);
}

static void print_fibonacci(void) {
    printf("Fibonacci(10) = %d\n", fibonacci(10));
}

static void print_prime_numbers(void) {
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    print_primes_rec(numbers, 6, 0);
    printf("\n");
}

static void print_sorted_array_and_max(void) {
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    print_array_rec(arr, size, 0);
    printf("\n");
    printf("Max value: %d\n", find_max(arr, size));
}

static void print_reversed_string(void) {
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);
}

static void print_factorial(void) {
    printf("Factorial(6) = %ld\n", factorial(6));
}

int main(void) {
    print_fibonacci();
    print_prime_numbers();
    print_sorted_array_and_max();
    print_reversed_string();
    print_factorial();
    return 0;
}