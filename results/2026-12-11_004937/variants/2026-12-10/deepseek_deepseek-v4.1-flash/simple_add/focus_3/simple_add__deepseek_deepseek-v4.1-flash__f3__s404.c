// transformed_add.c
#include <stdio.h>

static int recursive_sum(int accumulator, int delta) {
    if (delta == 0) {
        return accumulator;
    }
    if (delta > 0) {
        return recursive_sum(accumulator + 1, delta - 1);
    }
    return recursive_sum(accumulator - 1, delta + 1);
}

static int compute_total(int left_value, int right_value) {
    return recursive_sum(left_value, right_value);
}

static void print_result(int value) {
    printf("Result: %d\n", value);
}

int main(void) {
    int first_number = 5;
    int second_number = 7;
    int total = compute_total(first_number, second_number);
    print_result(total);
    return 0;
}