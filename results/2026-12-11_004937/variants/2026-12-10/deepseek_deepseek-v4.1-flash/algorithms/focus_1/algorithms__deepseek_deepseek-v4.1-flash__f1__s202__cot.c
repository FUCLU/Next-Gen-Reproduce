#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
int fib_calc(int value) {
    if (value <= 1) return value;
    return fib_calc(value - 1) + fib_calc(value - 2);
}

// Kiem tra so nguyen to
int check_prime(int candidate) {
    if (candidate < 2) return 0;
    long divisor = 2;
    while (divisor * divisor <= candidate) {
        if (candidate % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

// Sap xep bubble sort
void sort_bubble(int data[], long count) {
    long outer = 0;
    while (outer < count - 1) {
        long inner = 0;
        while (inner < count - outer - 1) {
            if (data[inner] > data[inner + 1]) {
                int swap_tmp = data[inner];
                data[inner] = data[inner + 1];
                data[inner + 1] = swap_tmp;
            }
            inner++;
        }
        outer++;
    }
}

// Tim so lon nhat trong mang
long get_max(int data[], long count) {
    long peak = data[0];
    long idx = 1;
    while (idx < count) {
        if (data[idx] > peak) peak = data[idx];
        idx++;
    }
    return peak;
}

// Dao nguoc chuoi
void invert_string(char *text) {
    long length = (long)strlen(text);
    long pos = 0;
    while (pos < length / 2) {
        char ch = text[pos];
        text[pos] = text[length - 1 - pos];
        text[length - 1 - pos] = ch;
        pos++;
    }
}

// Tinh giai thua
long fact_calc(long value) {
    if (value <= 1) return 1;
    return value * fact_calc(value - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fib_calc(10));

    // Test prime check
    int prime_candidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long pidx = 0;
    while (pidx < 6) {
        if (check_prime(prime_candidates[pidx])) {
            printf("%d ", prime_candidates[pidx]);
        }
        pidx++;
    }
    printf("\n");

    // Test sorting
    int values[] = {64, 25, 12, 22, 11, 90, 5};
    long count = 7;
    sort_bubble(values, count);
    printf("Sorted array: ");
    long sidx = 0;
    while (sidx < count) {
        printf("%d ", values[sidx]);
        sidx++;
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", get_max(values, count));

    // Test string reverse
    char message[] = "Hello World";
    invert_string(message);
    printf("Reversed: %s\n", message);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact_calc(6));

    return 0;
}