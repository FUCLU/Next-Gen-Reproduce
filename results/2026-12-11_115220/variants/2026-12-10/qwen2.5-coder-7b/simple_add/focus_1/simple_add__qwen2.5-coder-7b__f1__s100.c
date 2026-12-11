// simple_add.c
#include <stdio.h>

long sum(long a, long b) {
    return a + b;
}

int main() {
    long firstNumber = 5, secondNumber = 7;
    long outcome = sum(firstNumber, secondNumber);
    printf("Outcome: %ld\n", outcome);
    return 0;
}