#include <stdio.h>

static long compute_sum(long left_value, long right_value) {
    return left_value + right_value;
}

int main() {
    long first_number = 5L;
    long second_number = 7L;
    long result_value = compute_sum(first_number, second_number);
    printf("Result: %ld\n", result_value);
    return 0;
}