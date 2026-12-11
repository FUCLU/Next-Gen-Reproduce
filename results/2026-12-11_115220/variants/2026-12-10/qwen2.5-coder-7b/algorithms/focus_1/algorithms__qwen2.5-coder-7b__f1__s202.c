#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
long fib(int n) {
    if (n <= 1) return n;
    return fib(n - 1) + fib(n - 2);
}

// Kiem tra so nguyen to
int prime(int n) {
    if (n < 2) return 0;
    int i = 2;
    while (i * i <= n) {
        if (n % i == 0) return 0;
        i++;
    }
    return 1;
}

// Sap xep bubble sort
void bubble(int arr[], int size) {
    int i = 0;
    while (i < size - 1) {
        int j = 0;
        while (j < size - i - 1) {
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
            j++;
        }
        i++;
    }
}

// Tim so lon nhat trong mang
int max(int arr[], int size) {
    int max = arr[0];
    int i = 1;
    while (i < size) {
        if (arr[i] > max) max = arr[i];
        i++;
    }
    return max;
}

// Dao nguoc chuoi
void reverse(char *str) {
    int len = strlen(str);
    int i = 0;
    while (i < len / 2) {
        char temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
        i++;
    }
}

// Tinh giai thua
long fact(int n) {
    if (n <= 1) return 1;
    return n * fact(n - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fib(10));

    // Test prime check
    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int i = 0;
    while (i < 6) {
        if (prime(nums[i])) {
            printf("%d ", nums[i]);
        }
        i++;
    }
    printf("\n");

    // Test sorting
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble(arr, size);
    printf("Sorted array: ");
    i = 0;
    while (i < size) {
        printf("%d ", arr[i]);
        i++;
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", max(arr, size));

    // Test string reverse
    char str[] = "Hello World";
    reverse(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact(6));

    return 0;
}