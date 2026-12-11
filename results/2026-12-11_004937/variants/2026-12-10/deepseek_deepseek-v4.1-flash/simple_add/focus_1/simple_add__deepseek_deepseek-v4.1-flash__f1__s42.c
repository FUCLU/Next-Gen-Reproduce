#include <stdio.h>

long add_long(long lhs, long rhs) {
    return lhs + rhs;
}

int main(void) {
    long first_num = 5, second_num = 7;
    long sum_result = add_long(first_num, second_num);
    printf("Result: %ld\n", sum_result);
    return 0;
}