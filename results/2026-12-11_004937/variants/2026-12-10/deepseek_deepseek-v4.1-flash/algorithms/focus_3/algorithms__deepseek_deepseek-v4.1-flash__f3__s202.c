#include <stdio.h>

int fibo(int term) {
    if (term <= 1) return term;
    return fibo(term - 1) + fibo(term - 2);
}

int prime_checker(int value, int factor) {
    if (value < 2) return 0;
    if (factor * factor > value) return 1;
    if (value % factor == 0) return 0;
    return prime_checker(value, factor + 1);
}

int is_prime(int value) {
    return prime_checker(value, 2);
}

void bubble_pass(int a[], int len, int pos) {
    if (pos >= len - 1) return;
    if (a[pos] > a[pos + 1]) {
        int tmp = a[pos];
        a[pos] = a[pos + 1];
        a[pos + 1] = tmp;
    }
    bubble_pass(a, len, pos + 1);
}

void bubble_sort(int a[], int len) {
    if (len <= 1) return;
    bubble_pass(a, len, 0);
    bubble_sort(a, len - 1);
}

int max_helper(int a[], int len, int idx, int cur_max) {
    if (idx >= len) return cur_max;
    if (a[idx] > cur_max) cur_max = a[idx];
    return max_helper(a, len, idx + 1, cur_max);
}

int find_max(int a[], int len) {
    return max_helper(a, len, 1, a[0]);
}

void reverse_helper(char *s, int left, int right) {
    if (left >= right) return;
    char tmp = s[left];
    s[left] = s[right];
    s[right] = tmp;
    reverse_helper(s, left + 1, right - 1);
}

void reverse_string(char *s) {
    int len = 0;
    while (s[len] != '\0') len++;
    reverse_helper(s, 0, len - 1);
}

long factorial(int num) {
    if (num <= 1) return 1;
    return num * factorial(num - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", fibo(10));

    int vals[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int idx = 0;
    while (idx < 6) {
        if (is_prime(vals[idx])) {
            printf("%d ", vals[idx]);
        }
        idx++;
    }
    printf("\n");

    int data[] = {64, 25, 12, 22, 11, 90, 5};
    int len = 7;
    bubble_sort(data, len);
    printf("Sorted array: ");
    idx = 0;
    while (idx < len) {
        printf("%d ", data[idx]);
        idx++;
    }
    printf("\n");

    printf("Max value: %d\n", find_max(data, len));

    char text[] = "Hello World";
    reverse_string(text);
    printf("Reversed: %s\n", text);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}