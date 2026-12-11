#include <stdio.h>
#include <string.h>

int fib_rec(int term) {
    if (term <= 1) return term;
    return fib_rec(term - 1) + fib_rec(term - 2);
}

int prime_check(int value, int divisor) {
    if (value < 2) return 0;
    if (divisor * divisor > value) return 1;
    if (value % divisor == 0) return 0;
    return prime_check(value, divisor + 1);
}

int is_prime(int value) {
    return prime_check(value, 2);
}

void bubble_pass(int data[], int pos, int end) {
    int tmp;
    if (pos >= end) return;
    if (data[pos] > data[pos + 1]) {
        tmp = data[pos];
        data[pos] = data[pos + 1];
        data[pos + 1] = tmp;
    }
    bubble_pass(data, pos + 1, end);
}

void bubble_sort_rec(int data[], int count) {
    if (count <= 1) return;
    bubble_pass(data, 0, count - 1);
    bubble_sort_rec(data, count - 1);
}

int max_rec(int data[], int length, int pos, int current) {
    if (pos >= length) return current;
    if (data[pos] > current) current = data[pos];
    return max_rec(data, length, pos + 1, current);
}

int find_max(int data[], int length) {
    return max_rec(data, length, 1, data[0]);
}

void reverse_rec(char *text, int left, int right) {
    char tmp;
    if (left >= right) return;
    tmp = text[left];
    text[left] = text[right];
    text[right] = tmp;
    reverse_rec(text, left + 1, right - 1);
}

void reverse_string(char *text) {
    int length = strlen(text);
    reverse_rec(text, 0, length - 1);
}

long factorial_rec(int value) {
    if (value <= 1) return 1;
    return value * factorial_rec(value - 1);
}

int main(void) {
    int nums[] = {2, 7, 10, 13, 15, 17};
    int data[] = {64, 25, 12, 22, 11, 90, 5};
    int length = 7;
    int pos = 0;
    int idx = 0;
    char text[] = "Hello World";

    printf("Fibonacci(10) = %d\n", fib_rec(10));

    printf("Prime numbers: ");
    while (pos < 6) {
        if (is_prime(nums[pos])) {
            printf("%d ", nums[pos]);
        }
        pos++;
    }
    printf("\n");

    bubble_sort_rec(data, length);
    printf("Sorted array: ");
    do {
        printf("%d ", data[idx]);
        idx++;
    } while (idx < length);
    printf("\n");

    printf("Max value: %d\n", find_max(data, length));

    reverse_string(text);
    printf("Reversed: %s\n", text);

    printf("Factorial(6) = %ld\n", factorial_rec(6));

    return 0;
}