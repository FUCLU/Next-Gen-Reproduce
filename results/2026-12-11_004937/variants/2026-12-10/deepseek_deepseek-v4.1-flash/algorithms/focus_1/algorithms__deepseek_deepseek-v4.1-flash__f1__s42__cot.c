#include <stdio.h>
#include <string.h>

long fib_value(long fib_n) {
    if (fib_n <= 1) return fib_n;
    return fib_value(fib_n - 1) + fib_value(fib_n - 2);
}

int check_prime(long prime_n) {
    if (prime_n < 2) return 0;
    long prime_i = 2;
    while (prime_i * prime_i <= prime_n) {
        if (prime_n % prime_i == 0) return 0;
        prime_i++;
    }
    return 1;
}

void sort_bubble(int data_arr[], long item_count) {
    long outer_i = 0;
    while (outer_i < item_count - 1) {
        long inner_j = 0;
        while (inner_j < item_count - outer_i - 1) {
            if (data_arr[inner_j] > data_arr[inner_j + 1]) {
                int swap_temp = data_arr[inner_j];
                data_arr[inner_j] = data_arr[inner_j + 1];
                data_arr[inner_j + 1] = swap_temp;
            }
            inner_j++;
        }
        outer_i++;
    }
}

long array_max(int data_arr[], long item_count) {
    long max_val = data_arr[0];
    long max_i = 1;
    while (max_i < item_count) {
        if (data_arr[max_i] > max_val) max_val = data_arr[max_i];
        max_i++;
    }
    return max_val;
}

void reverse_chars(char *text) {
    long text_len = (long)strlen(text);
    long rev_i = 0;
    while (rev_i < text_len / 2) {
        char rev_temp = text[rev_i];
        text[rev_i] = text[text_len - 1 - rev_i];
        text[text_len - 1 - rev_i] = rev_temp;
        rev_i++;
    }
}

long factorial_value(long fact_n) {
    if (fact_n <= 1) return 1;
    return fact_n * factorial_value(fact_n - 1);
}

int main() {
    printf("Fibonacci(10) = %ld\n", fib_value(10));

    int prime_candidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long num_i = 0;
    while (num_i < 6) {
        if (check_prime(prime_candidates[num_i])) {
            printf("%d ", prime_candidates[num_i]);
        }
        num_i++;
    }
    printf("\n");

    int sort_values[] = {64, 25, 12, 22, 11, 90, 5};
    long sort_size = 7;
    sort_bubble(sort_values, sort_size);
    printf("Sorted array: ");
    long print_i = 0;
    while (print_i < sort_size) {
        printf("%d ", sort_values[print_i]);
        print_i++;
    }
    printf("\n");

    printf("Max value: %ld\n", array_max(sort_values, sort_size));

    char text_buffer[] = "Hello World";
    reverse_chars(text_buffer);
    printf("Reversed: %s\n", text_buffer);

    printf("Factorial(6) = %ld\n", factorial_value(6));

    return 0;
}