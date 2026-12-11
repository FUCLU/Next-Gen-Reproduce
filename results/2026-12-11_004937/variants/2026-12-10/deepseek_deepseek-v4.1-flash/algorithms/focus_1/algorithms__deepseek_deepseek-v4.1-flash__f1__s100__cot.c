#include <stdio.h>
#include <string.h>

// Tinh Fibonacci bang de quy
long fib_calc(long num) {
    if (num <= 1) return num;
    return fib_calc(num - 1) + fib_calc(num - 2);
}

// Kiem tra so nguyen to
int prime_check(long num) {
    if (num < 2) return 0;
    long idx = 2;
    while (idx * idx <= num) {
        if (num % idx == 0) return 0;
        idx++;
    }
    return 1;
}

// Sap xep bubble sort
void sort_bubble(int values[], long count) {
    long i = 0;
    while (i < count - 1) {
        long j = 0;
        while (j < count - i - 1) {
            if (values[j] > values[j + 1]) {
                int tmp = values[j];
                values[j] = values[j + 1];
                values[j + 1] = tmp;
            }
            j++;
        }
        i++;
    }
}

// Tim so lon nhat trong mang
long max_in_array(int values[], long count) {
    long max_val = values[0];
    long idx = 1;
    while (idx < count) {
        if (values[idx] > max_val) max_val = values[idx];
        idx++;
    }
    return max_val;
}

// Dao nguoc chuoi
void reverse_text(char *text) {
    long length = (long)strlen(text);
    long idx = 0;
    while (idx < length / 2) {
        char tmp = text[idx];
        text[idx] = text[length - 1 - idx];
        text[length - 1 - idx] = tmp;
        idx++;
    }
}

// Tinh giai thua
long fact_calc(long num) {
    if (num <= 1) return 1;
    return num * fact_calc(num - 1);
}

int main() {
    // Test fibonacci
    printf("Fibonacci(10) = %ld\n", fib_calc(10));

    // Test prime check
    int nums[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long idx = 0;
    while (idx < 6) {
        if (prime_check(nums[idx])) {
            printf("%d ", nums[idx]);
        }
        idx++;
    }
    printf("\n");

    // Test sorting
    int data[] = {64, 25, 12, 22, 11, 90, 5};
    long data_count = 7;
    sort_bubble(data, data_count);
    printf("Sorted array: ");
    idx = 0;
    while (idx < data_count) {
        printf("%d ", data[idx]);
        idx++;
    }
    printf("\n");

    // Test max
    printf("Max value: %ld\n", max_in_array(data, data_count));

    // Test string reverse
    char msg[] = "Hello World";
    reverse_text(msg);
    printf("Reversed: %s\n", msg);

    // Test factorial
    printf("Factorial(6) = %ld\n", fact_calc(6));

    return 0;
}