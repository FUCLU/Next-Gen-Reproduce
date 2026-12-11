#include <stdio.h>
#include <string.h>

int fib_rec(int term) {
    if (term <= 1) return term;
    return fib_rec(term - 1) + fib_rec(term - 2);
}

int prime_helper(int value, int divisor) {
    if (value < 2) return 0;
    if (divisor * divisor > value) return 1;
    if (value % divisor == 0) return 0;
    return prime_helper(value, divisor + 1);
}

int prime_rec(int value) {
    return prime_helper(value, 2);
}

void swap_ints(int *x, int *y) {
    int tmp = *x;
    *x = *y;
    *y = tmp;
}

void bubble_pass(int data[], int idx, int length) {
    if (idx >= length - 1) return;
    if (data[idx] > data[idx + 1]) {
        swap_ints(&data[idx], &data[idx + 1]);
    }
    bubble_pass(data, idx + 1, length);
}

void bubble_sort_rec(int data[], int length) {
    if (length <= 1) return;
    bubble_pass(data, 0, length);
    bubble_sort_rec(data, length - 1);
}

int max_helper(int data[], int length, int idx, int current_max) {
    if (idx >= length) return current_max;
    if (data[idx] > current_max) current_max = data[idx];
    return max_helper(data, length, idx + 1, current_max);
}

int max_rec(int data[], int length) {
    return max_helper(data, length, 1, data[0]);
}

void reverse_helper(char *text, int left, int right) {
    if (left >= right) return;
    char tmp = text[left];
    text[left] = text[right];
    text[right] = tmp;
    reverse_helper(text, left + 1, right - 1);
}

void reverse_rec(char *text) {
    int len = strlen(text);
    reverse_helper(text, 0, len - 1);
}

long fact_rec(int n) {
    if (n <= 1) return 1;
    return n * fact_rec(n - 1);
}

int main(void) {
    int vals[] = {2, 7, 10, 13, 15, 17};
    int nums[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    int idx = 0;
    int k = 0;
    char msg[] = "Hello World";

    printf("Fibonacci(10) = %d\n", fib_rec(10));

    printf("Prime numbers: ");
    while (idx < 6) {
        if (prime_rec(vals[idx])) {
            printf("%d ", vals[idx]);
        }
        idx++;
    }
    printf("\n");

    bubble_sort_rec(nums, count);
    printf("Sorted array: ");
    if (count > 0) {
        do {
            printf("%d ", nums[k]);
            k++;
        } while (k < count);
    }
    printf("\n");

    printf("Max value: %d\n", max_rec(nums, count));

    reverse_rec(msg);
    printf("Reversed: %s\n", msg);

    printf("Factorial(6) = %ld\n", fact_rec(6));

    return 0;
}