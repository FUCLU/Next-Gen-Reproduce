// simple_add.c
#include <stdio.h>

long sum(long m, long n) {
    return m + n;
}

int main() {
    long a = 5, b = 7;
    long outcome = sum(a, b);
    printf("Outcome: %ld\n", outcome);
    return 0;
}