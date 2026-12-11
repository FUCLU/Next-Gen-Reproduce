#include <stdio.h>
#include <string.h>

void mat_mul(int a[2][2], int b[2][2], int res[2][2]) {
    int temp[2][2];
    for (int i = 1; i >= 0; i--) {
        for (int j = 1; j >= 0; j--) {
            temp[i][j] = 0;
            for (int k = 1; k >= 0; k--) {
                temp[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    for (int i = 1; i >= 0; i--) {
        for (int j = 1; j >= 0; j--) {
            res[i][j] = temp[i][j];
        }
    }
}

int fibonacci(int n) {
    int base[2][2] = {{1, 1}, {1, 0}};
    int result[2][2] = {{1, 0}, {0, 1}};
    int temp[2][2];
    for (int bit = 31; bit >= 0; bit--) {
        mat_mul(result, result, temp);
        for (int i = 1; i >= 0; i--) {
            for (int j = 1; j >= 0; j--) {
                result[i][j] = temp[i][j];
            }
        }
        if ((n >> bit) & 1) {
            mat_mul(result, base, temp);
            for (int i = 1; i >= 0; i--) {
                for (int j = 1; j >= 0; j--) {
                    result[i][j] = temp[i][j];
                }
            }
        }
    }
    return result[0][1];
}

int is_prime(int n) {
    if (n < 2) return 0;
    for (int d = n - 1; d >= 2; d--) {
        if (n % d == 0) return 0;
    }
    return 1;
}

void bubble_sort(int arr[], int size) {
    for (int i = 0; i < size - 1; i++) {
        for (int j = size - 1; j > i; j--) {
            if (arr[j] < arr[j - 1]) {
                int temp[1];
                temp[0] = arr[j];
                arr[j] = arr[j - 1];
                arr[j - 1] = temp[0];
            }
        }
    }
}

int find_max(int arr[], int size) {
    int max_val[1];
    max_val[0] = arr[size - 1];
    for (int i = size - 2; i >= 0; i--) {
        if (arr[i] > max_val[0]) {
            max_val[0] = arr[i];
        }
    }
    return max_val[0];
}

void reverse_string(char *str) {
    int len = strlen(str);
    for (int i = len - 1; i >= len / 2; i--) {
        char temp[1];
        temp[0] = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp[0];
    }
}

long factorial(int n) {
    long fact[1];
    fact[0] = 1;
    for (int i = n; i >= 2; i--) {
        fact[0] *= i;
    }
    return fact[0];
}

int main() {
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    int numbers[] = {2, 7, 10, 13, 15, 17};
    int primes[6];
    int prime_count = 0;
    for (int i = 5; i >= 0; i--) {
        if (is_prime(numbers[i])) {
            primes[prime_count] = numbers[i];
            prime_count++;
        }
    }
    printf("Prime numbers: ");
    for (int i = prime_count - 1; i >= 0; i--) {
        printf("%d ", primes[i]);
    }
    printf("\n");

    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int i = 0; i < size; i++) {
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