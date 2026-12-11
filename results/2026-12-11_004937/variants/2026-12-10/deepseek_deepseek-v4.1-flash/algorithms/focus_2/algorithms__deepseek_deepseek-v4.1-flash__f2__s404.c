#include <stdio.h>
#include <string.h>

int fib_memo[64];

int fibonacci(int n) {
    static int ready = 0;
    if (!ready) {
        for (int i = 0; i < 64; i++) {
            fib_memo[i] = -1;
        }
        ready = 1;
    }

    if (n <= 1) return n;
    if (fib_memo[n] != -1) return fib_memo[n];

    fib_memo[n] = fibonacci(n - 1) + fibonacci(n - 2);
    return fib_memo[n];
}

int is_prime(int n) {
    if (n < 2) return 0;

    int prime_flag[1] = {1};
    int divisor = n / 2;

    while (divisor >= 2) {
        if (n % divisor == 0) {
            prime_flag[0] = 0;
            break;
        }
        divisor--;
    }

    return prime_flag[0];
}

void bubble_sort(int arr[], int size) {
    int pass = 0;

    while (pass < size - 1) {
        int idx = size - 1;

        while (idx > pass) {
            if (arr[idx - 1] > arr[idx]) {
                int temp = arr[idx - 1];
                arr[idx - 1] = arr[idx];
                arr[idx] = temp;
            }
            idx--;
        }

        pass++;
    }
}

int find_max(int arr[], int size) {
    int max_holder[1];
    max_holder[0] = arr[size - 1];

    int pos = size - 2;
    while (pos >= 0) {
        if (arr[pos] > max_holder[0]) {
            max_holder[0] = arr[pos];
        }
        pos--;
    }

    return max_holder[0];
}

void reverse_string(char *str) {
    int len = strlen(str);

    for (int right = len - 1; right >= len / 2; right--) {
        int left = len - 1 - right;
        char tmp = str[left];
        str[left] = str[right];
        str[right] = tmp;
    }
}

long factorial(int n) {
    long fact_store[1];
    fact_store[0] = 1;

    for (int factor = n; factor > 1; factor--) {
        fact_store[0] *= factor;
    }

    return fact_store[0];
}

int main() {
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    int test_values[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        if (is_prime(test_values[i])) {
            printf("%d ", test_values[i]);
        }
    }
    printf("\n");

    int data_set[] = {64, 25, 12, 22, 11, 90, 5};
    int data_len = 7;

    bubble_sort(data_set, data_len);

    printf("Sorted array: ");
    for (int i = 0; i < data_len; i++) {
        printf("%d ", data_set[i]);
    }
    printf("\n");

    printf("Max value: %d\n", find_max(data_set, data_len));

    char text[] = "Hello World";
    reverse_string(text);
    printf("Reversed: %s\n", text);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}