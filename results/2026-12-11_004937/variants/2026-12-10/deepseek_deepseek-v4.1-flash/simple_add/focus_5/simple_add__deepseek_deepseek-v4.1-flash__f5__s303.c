#include <stdio.h>

int sum_pair(const int *lhs, const int *rhs) {
    return *lhs + *rhs;
}

int main(void) {
    int alpha = 5;
    int beta = 7;
    int operands[2] = { alpha, beta };
    int *ptr = operands;
    int total = 0;
    int *total_ptr = &total;
    int step = 0;

    while (step < 1) {
        *total_ptr = sum_pair(ptr, ptr + 1);
        ++step;
    }

    printf("Result: %d\n", *total_ptr);
    return 0;
}