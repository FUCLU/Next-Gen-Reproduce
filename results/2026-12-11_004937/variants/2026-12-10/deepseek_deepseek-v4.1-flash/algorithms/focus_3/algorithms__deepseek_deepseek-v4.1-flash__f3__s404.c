#include <stdio.h>
#include <string.h>

int fib_rec(int n) {
    if (n <= 1) return n;
    return fib_rec(n - 1) + fib_rec(n - 2);
}

int prime_check_rec(int n, int divisor) {
    if (n < 2) return 0;
    if (divisor * divisor > n) return 1;
    if (n % divisor == 0) return 0;
    return prime_check_rec(n, divisor + 1);
}

int prime_check(int n) {
    return prime_check_rec(n, 2);
}

void swap_ints(int *x, int *y) {
    int tmp = *x;
    *x = *y;
    *y = tmp;
}

void bubble_pass_rec(int a[], int idx, int limit) {
    if (idx >= limit - 1) return;
    if (a[idx] > a[idx + 1]) {
        swap_ints(&a[idx], &a[idx + 1]);
    }
    bubble_pass_rec(a, idx + 1, limit);
}

void recursive_bubble_sort(int a[], int n) {
    if (n <= 1) return;
    bubble_pass_rec(a, 0, n);
    recursive_bubble_sort(a, n - 1);
}

int max_rec(int a[], int idx, int n, int best) {
    if (idx >= n) return best;
    if (a[idx] > best) best = a[idx];
    return max_rec(a, idx + 1, n, best);
}

int recursive_max(int a[], int n) {
    return max_rec(a, 1, n, a[0]);
}

void reverse_rec(char *s, int left, int right) {
    if (left >= right) return;
    char tmp = s[left];
    s[left] = s[right];
    s[right] = tmp;
    reverse_rec(s, left + 1, right - 1);
}

void recursive_reverse(char *s) {
    int len = strlen(s);
    reverse_rec(s, 0, len - 1);
}

long recursive_factorial(int n) {
    if (n <= 1) return 1;
    return n * recursive_factorial(n - 1);
}

int main() {
    int p, s;
    int prime_list[] = {2, 7, 10, 13, 15, 17};
    int prime_count = 6;
    int sort_data[] = {64, 25, 12, 22, 11, 90, 5};
    int sort_len = 7;
    char text[] = "Hello World";

    printf("Fibonacci(10) = %d\n", fib_rec(10));

    printf("Prime numbers: ");
    p = 0;
    while (p < prime_count) {
        if (prime_check(prime_list[p])) {
            printf("%d ", prime_list[p]);
        }
        p++;
    }
    printf("\n");

    recursive_bubble_sort(sort_data, sort_len);
    printf("Sorted array: ");
    s = 0;
    while (s < sort_len) {
        printf("%d ", sort_data[s]);
        s++;
    }
    printf("\n");

    printf("Max value: %d\n", recursive_max(sort_data, sort_len));

    recursive_reverse(text);
    printf("Reversed: %s\n", text);

    printf("Factorial(6) = %ld\n", recursive_factorial(6));

    return 0;
}