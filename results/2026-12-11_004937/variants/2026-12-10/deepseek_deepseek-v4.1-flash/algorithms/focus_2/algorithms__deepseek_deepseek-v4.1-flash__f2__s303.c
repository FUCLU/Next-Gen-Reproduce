#include <stdio.h>
#include <string.h>

int fib_calc(int num) {
    if (num < 2) return num;
    long long base[2][2] = {{1, 1}, {1, 0}};
    long long acc[2][2] = {{1, 0}, {0, 1}};
    int bit = 31;
    while (bit >= 0) {
        long long a = acc[0][0], b = acc[0][1], c = acc[1][0], d = acc[1][1];
        acc[0][0] = a * a + b * c;
        acc[0][1] = a * b + b * d;
        acc[1][0] = c * a + d * c;
        acc[1][1] = c * b + d * d;
        if ((num >> bit) & 1) {
            long long e = acc[0][0], f = acc[0][1], g = acc[1][0], h = acc[1][1];
            acc[0][0] = e * base[0][0] + f * base[1][0];
            acc[0][1] = e * base[0][1] + f * base[1][1];
            acc[1][0] = g * base[0][0] + h * base[1][0];
            acc[1][1] = g * base[0][1] + h * base[1][1];
        }
        bit--;
    }
    return (int)acc[0][1];
}

int check_prime(int val) {
    int v[1] = {val};
    if (v[0] < 2) return 0;
    int div = v[0] - 1;
    while (div >= 2) {
        if (v[0] % div == 0) return 0;
        div--;
    }
    return 1;
}

void sort_bubble(int a[], int sz) {
    int outer = sz - 1;
    while (outer > 0) {
        int inner = sz - 1;
        while (inner >= sz - outer) {
            if (a[inner] < a[inner - 1]) {
                int tmp[1] = {a[inner]};
                a[inner] = a[inner - 1];
                a[inner - 1] = tmp[0];
            }
            inner--;
        }
        outer--;
    }
}

int get_max(int a[], int sz) {
    int mx[1] = {a[0]};
    int idx = sz - 1;
    while (idx >= 0) {
        if (a[idx] > mx[0]) {
            mx[0] = a[idx];
        }
        idx--;
    }
    return mx[0];
}

void reverse_str(char *s) {
    int l = strlen(s);
    int idx = l - 1;
    while (idx >= l / 2) {
        char tmp[1] = {s[idx]};
        s[idx] = s[l - 1 - idx];
        s[l - 1 - idx] = tmp[0];
        idx--;
    }
}

long fact_calc(int num) {
    long fact[1] = {1};
    int i = num;
    while (i >= 1) {
        fact[0] *= i;
        i--;
    }
    return fact[0];
}

int main() {
    printf("Fibonacci(10) = %d\n", fib_calc(10));

    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int idx[1] = {0};
    while (idx[0] < 6) {
        if (check_prime(nums[idx[0]])) {
            printf("%d ", nums[idx[0]]);
        }
        idx[0]++;
    }
    printf("\n");

    int arr2[] = {64, 25, 12, 22, 11, 90, 5};
    int sz2[1] = {7};
    sort_bubble(arr2, sz2[0]);
    printf("Sorted array: ");
    int k[1] = {0};
    while (k[0] < sz2[0]) {
        printf("%d ", arr2[k[0]]);
        k[0]++;
    }
    printf("\n");

    printf("Max value: %d\n", get_max(arr2, sz2[0]));

    char str2[] = "Hello World";
    reverse_str(str2);
    printf("Reversed: %s\n", str2);

    printf("Factorial(6) = %ld\n", fact_calc(6));

    return 0;
}