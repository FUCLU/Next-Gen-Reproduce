#include <stdio.h>
#include <string.h>

static inline int fib(int x) {
    switch (x <= 1) {
        case 1: return x;
        default: return fib(x - 1) + fib(x - 2);
    }
}

static inline int is_prime_num(int x) {
    switch (x < 2) {
        case 1: return 0;
        default: break;
    }
    int k = 2;
    while (k * k <= x) {
        switch (x % k) {
            case 0: return 0;
            default: break;
        }
        k++;
    }
    return 1;
}

static inline void sort_bubble(int a[], int len) {
    int i = 0;
    while (i < len - 1) {
        int j = 0;
        while (j < len - i - 1) {
            switch (a[j] > a[j + 1]) {
                case 1: {
                    int tmp = a[j];
                    a[j] = a[j + 1];
                    a[j + 1] = tmp;
                } break;
                default: break;
            }
            j++;
        }
        i++;
    }
}

static inline int max_in_array(int a[], int len) {
    int mx = a[0];
    int i = 1;
    while (i < len) {
        switch (a[i] > mx) {
            case 1: mx = a[i]; break;
            default: break;
        }
        i++;
    }
    return mx;
}

static inline void reverse_str(char *s) {
    int l = strlen(s);
    int i = 0;
    while (i < l / 2) {
        char t = s[i];
        s[i] = s[l - 1 - i];
        s[l - 1 - i] = t;
        i++;
    }
}

static inline long fact(int x) {
    switch (x <= 1) {
        case 1: return 1;
        default: return x * fact(x - 1);
    }
}

int main() {
    printf("Fibonacci(10) = %d\n", fib(10));

    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int idx = 0;
    do {
        switch (is_prime_num(nums[idx])) {
            case 1: printf("%d ", nums[idx]); break;
            default: break;
        }
        idx++;
    } while (idx < 6);
    printf("\n");

    int arr2[] = {64, 25, 12, 22, 11, 90, 5};
    int sz = 7;
    sort_bubble(arr2, sz);
    printf("Sorted array: ");
    int k = 0;
    while (k < sz) {
        printf("%d ", arr2[k]);
        k++;
    }
    printf("\n");

    printf("Max value: %d\n", max_in_array(arr2, sz));

    char str2[] = "Hello World";
    reverse_str(str2);
    printf("Reversed: %s\n", str2);

    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}