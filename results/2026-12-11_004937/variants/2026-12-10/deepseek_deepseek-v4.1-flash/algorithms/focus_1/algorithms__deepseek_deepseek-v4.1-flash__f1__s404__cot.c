#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
int fib_calc(int m) {
    if (m <= 1) return m;
    return fib_calc(m - 1) + fib_calc(m - 2);
}

// Kiem tra so nguyen to
int chk_prime(int num) {
    if (num < 2) return 0;
    long idx = 2;
    while (idx * idx <= num) {
        if (num % idx == 0) return 0;
        idx++;
    }
    return 1;
}

// Sap xep bubble sort
void sort_bubble(int a[], int sz) {
    long p = 0;
    while (p < sz - 1) {
        long q = 0;
        while (q < sz - p - 1) {
            if (a[q] > a[q + 1]) {
                int tmp = a[q];
                a[q] = a[q + 1];
                a[q + 1] = tmp;
            }
            q++;
        }
        p++;
    }
}

// Tim so lon nhat trong mang
int arr_max(int a[], int sz) {
    long mx = a[0];
    long idx = 1;
    while (idx < sz) {
        if (a[idx] > mx) mx = a[idx];
        idx++;
    }
    return (int)mx;
}

// Dao nguoc chuoi
void rev_str(char *s) {
    long ln = strlen(s);
    long idx = 0;
    while (idx < ln / 2) {
        char ch = s[idx];
        s[idx] = s[ln - 1 - idx];
        s[ln - 1 - idx] = ch;
        idx++;
    }
}

// Tinh giai thua
long fact_calc(int m) {
    if (m <= 1) return 1;
    return m * fact_calc(m - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fib_calc(10));

    // Test prime check
    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long idx = 0;
    while (idx < 6) {
        if (chk_prime(nums[idx])) {
            printf("%d ", nums[idx]);
        }
        idx++;
    }
    printf("\n");

    // Test sorting
    int vals[] = {64, 25, 12, 22, 11, 90, 5};
    int cnt = 7;
    sort_bubble(vals, cnt);
    printf("Sorted array: ");
    idx = 0;
    while (idx < cnt) {
        printf("%d ", vals[idx]);
        idx++;
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", arr_max(vals, cnt));

    // Test string reverse
    char text[] = "Hello World";
    rev_str(text);
    printf("Reversed: %s\n", text);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact_calc(6));

    return 0;
}