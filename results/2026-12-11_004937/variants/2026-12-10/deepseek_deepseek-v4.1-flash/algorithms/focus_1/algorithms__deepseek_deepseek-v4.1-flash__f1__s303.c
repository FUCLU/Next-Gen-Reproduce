#include <stdio.h>
#include <string.h>

long fibonacci(long fib_in) {
    if (fib_in <= 1) return fib_in;
    return fibonacci(fib_in - 1) + fibonacci(fib_in - 2);
}

long is_prime(long num_val) {
    if (num_val < 2) return 0;
    long div = 2;
    while (div * div <= num_val) {
        if (num_val % div == 0) return 0;
        div++;
    }
    return 1;
}

void bubble_sort(long list[], long len_list) {
    long outer = 0;
    while (outer < len_list - 1) {
        long inner = 0;
        while (inner < len_list - outer - 1) {
            if (list[inner] > list[inner + 1]) {
                long swap_val = list[inner];
                list[inner] = list[inner + 1];
                list[inner + 1] = swap_val;
            }
            inner++;
        }
        outer++;
    }
}

long find_max(long list[], long len_list) {
    long max_val = list[0];
    long idx = 1;
    while (idx < len_list) {
        if (list[idx] > max_val) max_val = list[idx];
        idx++;
    }
    return max_val;
}

void reverse_string(char *text) {
    long length = strlen(text);
    long idx = 0;
    while (idx < length / 2) {
        char ch = text[idx];
        text[idx] = text[length - 1 - idx];
        text[length - 1 - idx] = ch;
        idx++;
    }
}

long factorial(long fact_in) {
    if (fact_in <= 1) return 1;
    return fact_in * factorial(fact_in - 1);
}

int main(void) {
    printf("Fibonacci(10) = %ld\n", fibonacci(10));

    long primes_arr[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long p_idx = 0;
    while (p_idx < 6) {
        if (is_prime(primes_arr[p_idx])) {
            printf("%ld ", primes_arr[p_idx]);
        }
        p_idx++;
    }
    printf("\n");

    long nums_arr[] = {64, 25, 12, 22, 11, 90, 5};
    long nums_len = 7;
    bubble_sort(nums_arr, nums_len);
    printf("Sorted array: ");
    long n_idx = 0;
    while (n_idx < nums_len) {
        printf("%ld ", nums_arr[n_idx]);
        n_idx++;
    }
    printf("\n");

    printf("Max value: %ld\n", find_max(nums_arr, nums_len));

    char msg[] = "Hello World";
    reverse_string(msg);
    printf("Reversed: %s\n", msg);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}