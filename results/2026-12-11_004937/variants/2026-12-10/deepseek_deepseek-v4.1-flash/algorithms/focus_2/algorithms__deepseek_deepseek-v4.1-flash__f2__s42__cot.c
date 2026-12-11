#include <stdio.h>
#include <string.h>

int fibonacci(int n) {
    if (n <= 1) return n;
    int fib_buf[2] = {0, 1};
    for (int i = n; i >= 2; --i) {
        int next = fib_buf[0] + fib_buf[1];
        fib_buf[0] = fib_buf[1];
        fib_buf[1] = next;
    }
    return fib_buf[1];
}

int is_prime(int n) {
    if (n < 2) return 0;
    for (int i = n - 1; i >= 2; --i) {
        if (n % i == 0) return 0;
    }
    return 1;
}

void bubble_sort(int arr[], int size) {
    for (int i = size - 1; i >= 1; --i) {
        for (int j = size - 1; j >= size - i; --j) {
            if (arr[j - 1] > arr[j]) {
                int temp = arr[j - 1];
                arr[j - 1] = arr[j];
                arr[j] = temp;
            }
        }
    }
}

int find_max(int arr[], int size) {
    int max_buf[1];
    max_buf[0] = arr[0];
    for (int i = size - 1; i >= 1; --i) {
        if (arr[i] > max_buf[0]) {
            max_buf[0] = arr[i];
        }
    }
    return max_buf[0];
}

void reverse_string(char *str) {
    int len = (int)strlen(str);
    for (int i = len - 1, j = 0; i > j; --i, ++j) {
        char temp = str[j];
        str[j] = str[i];
        str[i] = temp;
    }
}

long factorial(int n) {
    long fact_buf[1] = {1};
    for (int i = n; i >= 2; --i) {
        fact_buf[0] *= i;
    }
    return fact_buf[0];
}

int main() {
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    int numbers[] = {2, 7, 10, 13, 15, 17};
    int primes[6];
    int prime_count = 0;
    for (int i = 5; i >= 0; --i) {
        if (is_prime(numbers[i])) {
            primes[prime_count] = numbers[i];
            ++prime_count;
        }
    }
    printf("Prime numbers: ");
    for (int i = prime_count - 1; i >= 0; --i) {
        printf("%d ", primes[i]);
    }
    printf("\n");

    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; ++i) {
        printf("%d ", arr[i]);
    }
    printf("\n");

    printf("Max value: %d\n", find_max(arr, size));

    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}