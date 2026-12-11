#include <stdio.h>
#include <string.h>

int calc_fib(long num) {
    if (num <= 1) return (int)num;
    return calc_fib(num - 1) + calc_fib(num - 2);
}

int check_prime(long val) {
    if (val < 2) return 0;
    long idx = 2;
    while (idx * idx <= val) {
        if (val % idx == 0) return 0;
        idx++;
    }
    return 1;
}

void sort_bubble(int items[], long count) {
    long outer = 0;
    while (outer < count - 1) {
        long inner = 0;
        while (inner < count - outer - 1) {
            if (items[inner] > items[inner + 1]) {
                int swap_holder = items[inner];
                items[inner] = items[inner + 1];
                items[inner + 1] = swap_holder;
            }
            inner++;
        }
        outer++;
    }
}

int get_max(int items[], long count) {
    long max_val = items[0];
    long idx = 1;
    while (idx < count) {
        if (items[idx] > max_val) max_val = items[idx];
        idx++;
    }
    return (int)max_val;
}

void invert_string(char *text) {
    long length = (long)strlen(text);
    long idx = 0;
    while (idx < length / 2) {
        char ch = text[idx];
        text[idx] = text[length - 1 - idx];
        text[length - 1 - idx] = ch;
        idx++;
    }
}

long calc_fact(long num) {
    if (num <= 1) return 1;
    return num * calc_fact(num - 1);
}

int main() {
    printf("Fibonacci(10) = %d\n", calc_fib(10));

    int num_list[] = {2, 7, 10, 13, 15, 17};
    printf("Prime numbers: ");
    long idx = 0;
    while (idx < 6) {
        if (check_prime(num_list[idx])) {
            printf("%d ", num_list[idx]);
        }
        idx++;
    }
    printf("\n");

    int data_arr[] = {64, 25, 12, 22, 11, 90, 5};
    long data_len = 7;
    sort_bubble(data_arr, data_len);
    printf("Sorted array: ");
    idx = 0;
    while (idx < data_len) {
        printf("%d ", data_arr[idx]);
        idx++;
    }
    printf("\n");

    printf("Max value: %d\n", get_max(data_arr, data_len));

    char text_buf[] = "Hello World";
    invert_string(text_buf);
    printf("Reversed: %s\n", text_buf);

    printf("Factorial(6) = %ld\n", calc_fact(6));

    return 0;
}