#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
long fibonacci(long fib_num) {
    if (fib_num <= 1) return fib_num;
    return fibonacci(fib_num - 1) + fibonacci(fib_num - 2);
}

// Kiem tra so nguyen to
long is_prime(long prime_candidate) {
    if (prime_candidate < 2) return 0;
    long divisor = 2;
    while (divisor * divisor <= prime_candidate) {
        if (prime_candidate % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

// Sap xep bubble sort
void bubble_sort(long values[], long length) {
    long outer = 0;
    while (outer < length - 1) {
        long inner = 0;
        while (inner < length - outer - 1) {
            if (values[inner] > values[inner + 1]) {
                long swap_val = values[inner];
                values[inner] = values[inner + 1];
                values[inner + 1] = swap_val;
            }
            inner++;
        }
        outer++;
    }
}

// Tim so lon nhat trong mang
long find_max(long values[], long length) {
    long maximum = values[0];
    long index = 1;
    while (index < length) {
        if (values[index] > maximum) maximum = values[index];
        index++;
    }
    return maximum;
}

// Dao nguoc chuoi
void reverse_string(char *text) {
    long length = strlen(text);
    long left_idx = 0;
    while (left_idx < length / 2) {
        char tmp_char = text[left_idx];
        text[left_idx] = text[length - 1 - left_idx];
        text[length - 1 - left_idx] = tmp_char;
        left_idx++;
    }
}

// Tinh giai thua
long factorial(long fact_num) {
    if (fact_num <= 1) return 1;
    return fact_num * factorial(fact_num - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %ld\n", fibonacci(10));

    // Test prime check
    long prime_candidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long idx = 0;
    while (idx < 6) {
        if (is_prime(prime_candidates[idx])) {
            printf("%ld ", prime_candidates[idx]);
        }
        idx++;
    }
    printf("\n");

    // Test sorting
    long sort_values[] = {64, 25, 12, 22, 11, 90, 5};
    long sort_length = 7;
    bubble_sort(sort_values, sort_length);
    printf("Sorted array: ");
    long idx2 = 0;
    while (idx2 < sort_length) {
        printf("%ld ", sort_values[idx2]);
        idx2++;
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", find_max(sort_values, sort_length));

    // Test string reverse
    char message[] = "Hello World";
    reverse_string(message);
    printf("Reversed: %s\n", message);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}