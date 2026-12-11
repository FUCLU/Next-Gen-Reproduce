#include <stdio.h>
#include <string.h>

/* Fibonacci using recursion */
static inline int fibonacci(int value) {
    switch (value <= 1) {
        case 1:
            return value;
        default:
            return fibonacci(value - 1) + fibonacci(value - 2);
    }
}

/* Check if a number is prime */
static inline int is_prime(int value) {
    switch (value < 2) {
        case 1:
            return 0;
        default:
            break;
    }
    for (int i = 2; i * i <= value; i++) {
        switch (value % i == 0) {
            case 1:
                return 0;
            default:
                break;
        }
    }
    return 1;
}

/* Swap two integers */
static inline void swap_int(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

/* Bubble sort */
static inline void bubble_sort(int data[], int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            switch (data[j] > data[j + 1]) {
                case 1:
                    swap_int(&data[j], &data[j + 1]);
                    break;
                default:
                    break;
            }
        }
    }
}

/* Find maximum value in array */
static inline int find_max(int data[], int count) {
    int max = data[0];
    for (int i = 1; i < count; i++) {
        switch (data[i] > max) {
            case 1:
                max = data[i];
                break;
            default:
                break;
        }
    }
    return max;
}

/* Reverse a string in place */
static inline void reverse_string(char *text) {
    int len = (int)strlen(text);
    for (int i = 0; i < len / 2; i++) {
        char temp = text[i];
        text[i] = text[len - 1 - i];
        text[len - 1 - i] = temp;
    }
}

/* Compute factorial */
static inline long factorial(int value) {
    switch (value <= 1) {
        case 1:
            return 1;
        default:
            return value * factorial(value - 1);
    }
}

int main(void) {
    /* Compute all independent results first, then print in original order */
    int fib_result = fibonacci(10);

    int candidates[] = {2, 7, 10, 13, 15, 17};
    int prime_flags[6];
    for (int i = 0; i < 6; i++) {
        prime_flags[i] = is_prime(candidates[i]);
    }

    int data[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    bubble_sort(data, count);
    int max_result = find_max(data, count);

    char text[] = "Hello World";
    reverse_string(text);

    long fact_result = factorial(6);

    /* Output in exact original order */
    printf("Fibonacci(10) = %d\n", fib_result);

    printf("Prime numbers: ");
    for (int i = 0; i < 6; i++) {
        switch (prime_flags[i]) {
            case 1:
                printf("%d ", candidates[i]);
                break;
            default:
                break;
        }
    }
    printf("\n");

    printf("Sorted array: ");
    for (int i = 0; i < count; i++) {
        printf("%d ", data[i]);
    }
    printf("\n");

    printf("Max value: %d\n", max_result);

    printf("Reversed: %s\n", text);

    printf("Factorial(6) = %ld\n", fact_result);

    return 0;
}