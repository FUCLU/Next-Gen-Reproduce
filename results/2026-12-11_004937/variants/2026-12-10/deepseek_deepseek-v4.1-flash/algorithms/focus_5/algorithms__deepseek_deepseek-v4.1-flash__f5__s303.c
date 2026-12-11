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

void sort_ascending(int *data, int count) {
    int *limit = data + count - 1;
    while (limit > data) {
        int *cur = data;
        while (cur < limit) {
            if (*cur > *(cur + 1)) {
                int temp = *cur;
                *cur = *(cur + 1);
                *(cur + 1) = temp;
            }
            cur++;
        }
        limit--;
    }
}

int max_value(int *data, int count) {
    int *ptr = data;
    int *end = data + count;
    int max = *ptr;
    ptr++;
    while (ptr < end) {
        if (*ptr > max) max = *ptr;
        ptr++;
    }
    return max;
}

void reverse_text(char *text) {
    char *left = text;
    char *right = text + strlen(text) - 1;
    while (left < right) {
        char temp = *left;
        *left = *right;
        *right = temp;
        left++;
        right--;
    }
}

long fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", fib(10));

    int values[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int *vptr = values;
    int *vend = values + 6;
    while (vptr < vend) {
        if (prime_check(*vptr)) {
            printf("%d ", *vptr);
        }
        vptr++;
    }
    printf("\n");

    int data[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    sort_ascending(data, count);
    printf("Sorted array: ");
    int *dptr = data;
    int *dend = data + count;
    while (dptr < dend) {
        printf("%d ", *dptr);
        dptr++;
    }
    printf("\n");

    printf("Max value: %d\n", max_value(data, count));

    char message[] = "Hello World";
    reverse_text(message);
    printf("Reversed: %s\n", message);

    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}