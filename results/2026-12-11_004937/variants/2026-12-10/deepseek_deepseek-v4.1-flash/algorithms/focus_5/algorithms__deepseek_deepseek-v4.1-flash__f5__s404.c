#include <stdio.h>
#include <string.h>

int fibonacci(int num) {
    if (num <= 1) return num;
    return fibonacci(num - 1) + fibonacci(num - 2);
}

int is_prime(int num) {
    if (num < 2) return 0;
    int div = 2;
    while (div * div <= num) {
        if (num % div == 0) return 0;
        div++;
    }
    return 1;
}

void bubble_sort(int *data, int count) {
    int *end = data + count - 1;
    while (end > data) {
        int *cur = data;
        while (cur < end) {
            if (*cur > *(cur + 1)) {
                int tmp = *cur;
                *cur = *(cur + 1);
                *(cur + 1) = tmp;
            }
            cur++;
        }
        end--;
    }
}

int find_max(int *data, int count) {
    int max_val = *data;
    int *ptr = data + 1;
    int *end = data + count;
    while (ptr < end) {
        if (*ptr > max_val) max_val = *ptr;
        ptr++;
    }
    return max_val;
}

void reverse_string(char *text) {
    char *left = text;
    char *right = text + strlen(text) - 1;
    while (left < right) {
        char tmp = *left;
        *left = *right;
        *right = tmp;
        left++;
        right--;
    }
}

long factorial(int num) {
    if (num <= 1) return 1;
    return num * factorial(num - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", fibonacci(10));

    int candidates[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    int *cand_ptr = candidates;
    int *cand_end = candidates + 6;
    while (cand_ptr < cand_end) {
        if (is_prime(*cand_ptr)) {
            printf("%d ", *cand_ptr);
        }
        cand_ptr++;
    }
    printf("\n");

    int values[] = {64, 25, 12, 22, 11, 90, 5};
    int count = 7;
    bubble_sort(values, count);
    printf("Sorted array: ");
    int *val_ptr = values;
    int *val_end = values + count;
    while (val_ptr < val_end) {
        printf("%d ", *val_ptr);
        val_ptr++;
    }
    printf("\n");

    printf("Max value: %d\n", find_max(values, count));

    char message[] = "Hello World";
    reverse_string(message);
    printf("Reversed: %s\n", message);

    printf("Factorial(6) = %ld\n", factorial(6));

    return 0;
}