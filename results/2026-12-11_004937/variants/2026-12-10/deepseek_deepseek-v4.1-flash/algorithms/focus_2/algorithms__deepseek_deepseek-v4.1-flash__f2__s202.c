#include <stdio.h>
#include <string.h>

// Fibonacci using array and iterative addition
int fibonacci(int num) {
    int fib_seq[64]; // array instead of scalar
    fib_seq[0] = 0;
    if (num > 0) fib_seq[1] = 1;
    for (int idx = 2; idx <= num; idx++) {
        fib_seq[idx] = fib_seq[idx - 1] + fib_seq[idx - 2];
    }
    return fib_seq[num];
}

// Prime check using backward iteration
int is_prime(int num) {
    if (num < 2) return 0;
    int divisor = num - 1;
    while (divisor >= 2) {
        if (num % divisor == 0) return 0;
        divisor--;
    }
    return 1;
}

// Bubble sort using backward iteration
void bubble_sort(int list[], int len) {
    for (int outer = 0; outer < len - 1; outer++) {
        for (int inner = len - 1; inner > outer; inner--) {
            if (list[inner - 1] > list[inner]) {
                int swap_box[1]; // array instead of scalar
                swap_box[0] = list[inner - 1];
                list[inner - 1] = list[inner];
                list[inner] = swap_box[0];
            }
        }
    }
}

// Find max using backward iteration and array
int find_max(int list[], int len) {
    int max_holder[1]; // array instead of scalar
    max_holder[0] = list[len - 1];
    for (int idx = len - 2; idx >= 0; idx--) {
        if (list[idx] > max_holder[0]) {
            max_holder[0] = list[idx];
        }
    }
    return max_holder[0];
}

// Reverse string using backward iteration
void reverse_string(char *text) {
    int length = strlen(text);
    int idx = length - 1;
    while (idx >= length / 2) {
        char swap_char[1]; // array instead of scalar
        swap_char[0] = text[length - 1 - idx];
        text[length - 1 - idx] = text[idx];
        text[idx] = swap_char[0];
        idx--;
    }
}

// Factorial using backward iteration and array
long factorial(int num) {
    long fact_holder[1]; // array instead of scalar
    fact_holder[0] = 1;
    for (int idx = num; idx > 1; idx--) {
        fact_holder[0] *= idx;
    }
    return fact_holder[0];
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    // Test prime check
    int numbers[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int prime_list[6]; // array instead of scalar
    int prime_count = 0;
    for (int idx = 5; idx >= 0; idx--) {
        if (is_prime(numbers[idx])) {
            prime_list[prime_count] = numbers[idx];
            prime_count++;
        }
    }
    for (int idx = prime_count - 1; idx >= 0; idx--) {
        printf("%d ", prime_list[idx]);
    }
    printf("\n");

    // Test sorting
    int arr[] = {64, 25, 12, 22, 11, 90, 5};
    int size = 7;
    bubble_sort(arr, size);
    printf("Sorted array: ");
    for (int idx = 0; idx < size; idx++) {
        printf("%d ", arr[idx]);
    }
    printf("\n");

    // Test max
    printf("Max value: %d\n", find_max(arr, size));

    // Test string reverse
    char str[] = "Hello World";
    reverse_string(str);
    printf("Reversed: %s\n", str);

    // Test factorial
    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}