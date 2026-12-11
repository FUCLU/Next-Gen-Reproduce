#include <stdio.h>
#include <string.h>

int fib_value(int term) {
    if (term < 2) return term;
    return fib_value(term - 1) + fib_value(term - 2);
}

int has_factor(int candidate, int divisor) {
    if (divisor * divisor > candidate) return 0;
    if (candidate % divisor == 0) return 1;
    return has_factor(candidate, divisor + 1);
}

int prime_check(int candidate) {
    if (candidate < 2) return 0;
    return !has_factor(candidate, 2);
}

void bubble_scan(int data[], int length, int pass_index, int scan_index) {
    if (scan_index >= length - pass_index - 1) return;

    if (data[scan_index] > data[scan_index + 1]) {
        int swap_value = data[scan_index];
        data[scan_index] = data[scan_index + 1];
        data[scan_index + 1] = swap_value;
    }

    bubble_scan(data, length, pass_index, scan_index + 1);
}

void bubble_pass(int data[], int length, int pass_index) {
    if (pass_index >= length - 1) return;

    bubble_scan(data, length, pass_index, 0);
    bubble_pass(data, length, pass_index + 1);
}

void bubble_sort_recursive(int data[], int length) {
    bubble_pass(data, length, 0);
}

int max_from_index(int data[], int length, int position) {
    if (position == length - 1) return data[position];

    int rest_max = max_from_index(data, length, position + 1);
    return data[position] > rest_max ? data[position] : rest_max;
}

int find_max_recursive(int data[], int length) {
    return max_from_index(data, length, 0);
}

void reverse_range(char *text, int left, int right) {
    if (left >= right) return;

    char swap_char = text[left];
    text[left] = text[right];
    text[right] = swap_char;

    reverse_range(text, left + 1, right - 1);
}

void reverse_string_recursive(char *text) {
    int text_length = strlen(text);
    reverse_range(text, 0, text_length - 1);
}

long factorial_recursive(int value) {
    if (value <= 1) return 1;
    return value * factorial_recursive(value - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", fib_value(10));

    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int number_index = 0;
    while (number_index < 6) {
        if (prime_check(numbers[number_index])) {
            printf("%d ", numbers[number_index]);
        }
        number_index++;
    }
    printf("\n");

    int values[] = {64, 25, 12, 22, 11, 90, 5};
    int value_count = 7;
    bubble_sort_recursive(values, value_count);

    printf("Sorted array: ");
    int print_index = 0;
    while (print_index < value_count) {
        printf("%d ", values[print_index]);
        print_index++;
    }
    printf("\n");

    printf("Max value: %d\n", find_max_recursive(values, value_count));

    char message[] = "Hello World";
    reverse_string_recursive(message);
    printf("Reversed: %s\n", message);

    printf("Factorial(6) = %ld\n", factorial_recursive(6));

    return 0;
}