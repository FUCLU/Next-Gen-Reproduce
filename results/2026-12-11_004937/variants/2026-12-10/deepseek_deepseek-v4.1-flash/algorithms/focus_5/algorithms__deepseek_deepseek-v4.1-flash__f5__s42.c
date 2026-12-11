#include <stdio.h>

// Tinh Fibonacci bang de quy
int fibonacci(int value) {
    if (value <= 1) return value;
    return fibonacci(value - 1) + fibonacci(value - 2);
}

// Kiem tra so nguyen to
int is_prime(int num) {
    if (num < 2) return 0;
    int divisor = 2;
    while (divisor * divisor <= num) {
        if (num % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

// Sap xep bubble sort
void bubble_sort(int *base, int count) {
    int *outer = base;
    int *outer_end = base + count - 1;

    while (outer < outer_end) {
        int *inner = base;
        int *inner_end = outer_end - (outer - base);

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

// Tim so lon nhat trong mang
int find_max(const int *begin, const int *end) {
    int max_val = *begin;
    const int *cursor = begin + 1;

    while (cursor < end) {
        if (*cursor > max_val) max_val = *cursor;
        cursor++;
    }

    return max_val;
}

// Dao nguoc chuoi
void reverse_string(char *str) {
    char *left = str;
    char *right = str;

    while (*right != '\0') right++;
    if (right != str) right--;

    while (left < right) {
        char temp = *left;
        *left = *right;
        *right = temp;
        left++;
        right--;
    }
}

// Tinh giai thua
long factorial(int value) {
    if (value <= 1) return 1;
    return value * factorial(value - 1);
}

int main(void) {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    // Test prime check
    int prime_candidates[] = {2, 7, 10, 13, 15, 17};
    int *prime_cursor = prime_candidates;
    int *prime_stop = prime_candidates + 6;

    printf("Prime numbers: ");
    while (prime_cursor < prime_stop) {
        if (is_prime(*prime_cursor)) {
            printf("%d ", *prime_cursor);
        }
        prime_cursor++;
    }
    printf("\n");

    // Test sorting
    int sort_values[] = {64, 25, 12, 22, 11, 90, 5};
    int sort_count = 7;

    bubble_sort(sort_values, sort_count);

    printf("Sorted array: ");
    int *sort_cursor = sort_values;
    int *sort_stop = sort_values + sort_count;

    while (sort_cursor < sort_stop) {
        printf("%d ", *sort_cursor);
        sort_cursor++;
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", find_max(sort_values, sort_values + sort_count));

    // Test string reverse
    char message[] = "Hello World";
    reverse_string(message);
    printf("Reversed: %s\n", message);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}