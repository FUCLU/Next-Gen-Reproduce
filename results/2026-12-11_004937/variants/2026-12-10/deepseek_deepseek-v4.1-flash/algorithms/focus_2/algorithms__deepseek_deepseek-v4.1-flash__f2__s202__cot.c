#include <stdio.h>
#include <string.h>

/* Tinh Fibonacci bang de quy */
int fibonacci(int n) {
    if (n <= 1) return n;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/* Kiem tra so nguyen to */
int is_prime(int n) {
    if (n < 2) return 0;
    int i = n - 1;
    while (i >= 2) {
        if (n % i == 0) return 0;
        i--;
    }
    return 1;
}

/* Sap xep bubble sort */
void bubble_sort(int arr[], int size) {
    for (int i = size - 1; i > 0; i--) {
        for (int j = i; j > 0; j--) {
            if (arr[j - 1] > arr[j]) {
                int temp = arr[j - 1];
                arr[j - 1] = arr[j];
                arr[j] = temp;
            }
        }
    }
}

/* Tim so lon nhat trong mang */
int find_max(int arr[], int size) {
    int maxes[size];
    maxes[size - 1] = arr[size - 1];
    for (int i = size - 2; i >= 0; i--) {
        maxes[i] = (arr[i] > maxes[i + 1]) ? arr[i] : maxes[i + 1];
    }
    return maxes[0];
}

/* Dao nguoc chuoi */
void reverse_string(char *str) {
    int len = (int)strlen(str);
    char buffer[len + 1];
    int i = len - 1;
    int j = 0;
    while (i >= 0) {
        buffer[j] = str[i];
        j++;
        i--;
    }
    buffer[len] = '\0';
    i = 0;
    while (i < len) {
        str[i] = buffer[i];
        i++;
    }
}

/* Tinh giai thua */
long factorial(int n) {
    if (n <= 1) return 1;
    long fact[n + 1];
    fact[0] = 1;
    for (int i = 1; i <= n; i++) {
        fact[i] = fact[i - 1] * i;
    }
    return fact[n];
}

int main() {
    /* Test fibonacci */
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    /* Test prime check */
    int numbers[] = {2, 7, 10, 13, 15, 17};
    int primes[6];
    int prime_count = 0;
    for (int i = 5; i >= 0; i--) {
        if (is_prime(numbers[i])) {
            primes[5 - prime_count] = numbers[i];
            prime_count++;
        }
    }
    printf("Prime numbers: ");
    for (int i = 6 - prime_count; i < 6; i++) {
        printf("%d ", primes[i]);
    }
    printf("\n");

    /* Test sorting */
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    int sorted_buf[size];
    for (int i = size - 1; i >= 0; i--) {
        sorted_buf[i] = arr[i];
    }
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
        printf("%d ", sorted_buf[i]);
    }
    printf("\n");

    /* Test max */
    printf("Max value: %d\n", find_max(arr, size));

    /* Test string reverse */
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);

    /* Test factorial */
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}