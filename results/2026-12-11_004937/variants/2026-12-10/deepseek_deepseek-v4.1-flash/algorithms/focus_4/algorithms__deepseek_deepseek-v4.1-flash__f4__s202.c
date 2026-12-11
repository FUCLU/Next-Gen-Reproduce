#include <stdio.h>
#include <string.h>

static inline int fibo(int num) {
    switch (num <= 1) {
        case 1: return num;
        default: return fibo(num - 1) + fibo(num - 2);
    }
}

static inline int prime_check(int num) {
    switch (num < 2) {
        case 1: return 0;
        default: break;
    }
    int div = 2;
    while (div * div <= num) {
        switch (num % div) {
            case 0: return 0;
            default: break;
        }
        div++;
    }
    return 1;
}

static inline void bubble_sort(int a[], int len) {
    int i = 0;
    while (i < len - 1) {
        int j = 0;
        while (j < len - i - 1) {
            switch (a[j] > a[j + 1]) {
                case 1: {
                    int tmp = a[j];
                    a[j] = a[j + 1];
                    a[j + 1] = tmp;
                    break;
                }
                default: break;
            }
            j++;
        }
        i++;
    }
}

static inline int find_max(int a[], int len) {
    int max_val = a[0];
    int i = 1;
    while (i < len) {
        switch (a[i] > max_val) {
            case 1: max_val = a[i]; break;
            default: break;
        }
        i++;
    }
    return max_val;
}

static inline void reverse_string(char *text) {
    int len = strlen(text);
    int i = 0;
    while (i < len / 2) {
        char tmp = text[i];
        text[i] = text[len - 1 - i];
        text[len - 1 - i] = tmp;
        i++;
    }
}

static inline long factorial(int num) {
    switch (num <= 1) {
        case 1: return 1;
        default: return num * factorial(num - 1);
    }
}

int main(void) {
    printf("Fibonacci(10) = %d\n", fibo(10));

    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int idx = 0;
    while (idx < 6) {
        switch (prime_check(nums[idx])) {
            case 1: printf("%d ", nums[idx]); break;
            default: break;
        }
        idx++;
    }
    printf("\n");

    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int len = 7;
    bubble_sort(arr, len);
    printf("Sorted array: ");
    int k = 0;
    do {
        printf("%d ", arr[k]);
        k++;
    } while (k < len);
    printf("\n");

    printf("Max value: %d\n", find_max(arr, len));

    char text[] = "Hello World";
    reverse_string(text);
    printf("Reversed: %s\n", text);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}