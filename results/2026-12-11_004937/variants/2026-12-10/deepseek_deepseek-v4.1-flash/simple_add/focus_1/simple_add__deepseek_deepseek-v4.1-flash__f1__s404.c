#include <stdio.h>

long sum_values(long first, long second) {
    return first + second;
}

int main(void) {
    long alpha = 5L, beta = 7L;
    long total = sum_values(alpha, beta);
    printf("Result: %ld\n", total);
    return 0;
}