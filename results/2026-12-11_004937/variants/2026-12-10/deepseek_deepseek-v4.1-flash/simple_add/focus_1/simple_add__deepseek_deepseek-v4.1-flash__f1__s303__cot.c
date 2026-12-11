/* simple_add.c */
#include <stdio.h>

long compute_sum(long lhs, long rhs) {
    return lhs + rhs;
}

int main() {
    long first_value = 5L, second_value = 7L;
    long sum_result = compute_sum(first_value, second_value);
    printf("Result: %ld\n", sum_result);
    return 0;
}