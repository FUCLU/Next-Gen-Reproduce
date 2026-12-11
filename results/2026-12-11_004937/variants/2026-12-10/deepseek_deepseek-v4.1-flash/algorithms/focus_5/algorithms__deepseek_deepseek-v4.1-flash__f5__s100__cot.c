#include <stdio.h>
#include <string.h>

int fib(int n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

int is_prime(int n) {
    if (n < 2) return 0;
    for (int i = 2; i * i <= n; i++) {
        if (n % i == 0) return 0;
    }
    return 1;
}

void sort_bubble(int *data, int count) {
    int *end = data + count;
    for (int *i = data; i < end - 1; i++) {
        int *inner_end = end - 1 - (i - data);
        for (int *j = data; j < inner_end; j++) {
            if (*j > *(j + 1)) {
                int tmp = *j;
                *j = *(j + 1);
                *(j + 1) = tmp;
            }
        }
    }
}

int max_in_array(int *data, int count) {
    int maximum = *data;
    int *end = data + count;
    for (int *p = data + 1; p < end; p++) {
        if (*p > maximum) maximum = *p;
    }
    return maximum;
}

void reverse_in_place(char *text) {
    char *end = text + strlen(text) - 1;
    while (text < end) {
        char tmp = *text;
        *text = *end;
        *end = tmp;
        text++;
        end--;
    }
}

long fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", fib(10));

    int prime_candidates[] = {2, 7, 10, 13, 15, 17};
    int *prime_end = prime_candidates + 6;
    printf("Prime numbers: ");
    int *p = prime_candidates;
    while (p < prime_end) {
        if (is_prime(*p)) {
            printf("%d ", *p);
        }
        p++;
    }
    printf("\n");

    int data[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    sort_bubble(data, count);
    printf("Sorted array: ");
    p = data;
    while (p < data + count) {
        printf("%d ", *p);
        p++;
    }
    printf("\n");

    printf("Max value: %d\n", max_in_array(data, count));

    char text[] = "Hello World";
    reverse_in_place(text);
    printf("Reversed: %s\n", text);

    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}