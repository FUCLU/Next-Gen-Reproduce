/* simple_add.c */
#include <stdio.h>

long compute_sum(long lhs, long rhs) {
    return lhs + rhs;
}

int main(void) {
    long first_value = 5;
    long second_value = 7;
    long total = compute_sum(first_value, second_value);
    printf("Result: %ld\n", total);
    return 0;
}