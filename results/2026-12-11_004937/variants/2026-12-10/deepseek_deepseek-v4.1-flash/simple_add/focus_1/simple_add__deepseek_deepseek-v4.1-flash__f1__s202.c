#include <stdio.h>

long compute_sum(long first, long second) {
    return first + second;
}

int main(void) {
    long alpha = 5, beta = 7;
    long total = compute_sum(alpha, beta);
    printf("Result: %ld\n", total);
    return 0;
}