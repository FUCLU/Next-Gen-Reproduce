#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
int fib_rec(int num) {
    if (num <= 1) return num;
    return fib_rec(num - 1) + fib_rec(num - 2);
}

// Kiem tra so nguyen to
int prime_check(int val) {
    if (val < 2) return 0;
    int div = 2;
    while (div * div <= val) {
        if (val % div == 0) return 0;
        ++div;
    }
    return 1;
}

// Sap xep bubble sort dung con tro
void bubble_sort_ptr(int *base, int count) {
    int *outer = base;
    int *last = base + count - 1;
    while (outer < last) {
        int *inner = base;
        int *inner_end = last - (outer - base);
        while (inner < inner_end) {
            if (*inner > *(inner + 1)) {
                int temp = *inner;
                *inner = *(inner + 1);
                *(inner + 1) = temp;
            }
            ++inner;
        }
        ++outer;
    }
}

// Tim so lon nhat trong mang
int max_in_array(const int *base, int count) {
    int max_val = *base;
    const int *ptr = base + 1;
    const int *end = base + count;
    while (ptr < end) {
        if (*ptr > max_val) max_val = *ptr;
        ++ptr;
    }
    return max_val;
}

// Dao nguoc chuoi dung con tro
void reverse_text(char *text) {
    char *left = text;
    char *right = text + strlen(text) - 1;
    while (left < right) {
        char temp = *left;
        *left = *right;
        *right = temp;
        ++left;
        --right;
    }
}

// Tinh giai thua
long fact_rec(int num) {
    if (num <= 1) return 1;
    return num * fact_rec(num - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fib_rec(10));

    // Test prime check
    int candidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int *cand_ptr = candidates;
    int *cand_end = candidates + 6;
    while (cand_ptr < cand_end) {
        if (prime_check(*cand_ptr)) {
            printf("%d ", *cand_ptr);
        }
        ++cand_ptr;
    }
    printf("\n");

    // Test sorting
    int values[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    bubble_sort_ptr(values, count);
    printf("Sorted array: ");
    int *val_ptr = values;
    int *val_end = values + count;
    if (val_ptr < val_end) {
        do {
            printf("%d ", *val_ptr);
            ++val_ptr;
        } while (val_ptr < val_end);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", max_in_array(values, count));

    // Test string reverse
    char message[] = "Hello World";
    reverse_text(message);
    printf("Reversed: %s\n", message);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact_rec(6));

    return 0;
}