#include <stdio.h>
#include <string.h>

int fib(int term) {
    if (term <= 1) return term;
    return fib(term - 1) + fib(term - 2);
}

int prime_check(int value) {
    if (value < 2) return 0;
    int divisor = 2;
    while (divisor * divisor <= value) {
        if (value % divisor == 0) return 0;
        divisor++;
    }
    return 1;
}

void sort_bubble(int *data, int count) {
    int *limit = data + count;
    while (data < limit - 1) {
        int *scan = data;
        while (scan < limit - 1) {
            if (*scan > *(scan + 1)) {
                int temp = *scan;
                *scan = *(scan + 1);
                *(scan + 1) = temp;
            }
            scan++;
        }
        limit--;
    }
}

int max_in_array(int *data, int count) {
    int *ptr = data;
    int *stop = data + count;
    int max_val = *ptr;
    while (++ptr < stop) {
        if (*ptr > max_val) max_val = *ptr;
    }
    return max_val;
}

void reverse_text(char *text) {
    char *left = text;
    char *right = text + strlen(text) - 1;
    while (left < right) {
        char tmp = *left;
        *left = *right;
        *right = tmp;
        left++;
        right--;
    }
}

long fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int main(void) {
    printf("Fibonacci(10) = %d\n", fib(10));

    int primes_candidates[] = {2, 7, 10, 13, 15, 17};
    int *candidate_ptr = primes_candidates;
    int *candidate_end = primes_candidates + 6;
    printf("Prime numbers: ");
    while (candidate_ptr < candidate_end) {
        if (prime_check(*candidate_ptr)) {
            printf("%d ", *candidate_ptr);
        }
        candidate_ptr++;
    }
    printf("\n");

    int values[] = {64, 25, 12, 22, 11, 90, 5};
    int value_count = 7;
    sort_bubble(values, value_count);
    printf("Sorted array: ");
    int *value_ptr = values;
    int *value_end = values + value_count;
    if (value_ptr < value_end) {
        do {
            printf("%d ", *value_ptr);
            value_ptr++;
        } while (value_ptr < value_end);
    }
    printf("\n");

    printf("Max value: %d\n", max_in_array(values, value_count));

    char message[] = "Hello World";
    reverse_text(message);
    printf("Reversed: %s\n", message);

    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}